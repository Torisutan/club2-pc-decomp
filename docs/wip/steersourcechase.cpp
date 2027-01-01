#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "mcai/pathfind.h"
#include "mcgame/racemgr.h"
#include "core/output.h"
#include <float.h>

extern aiSteerSegment FoundSegments[aiSteerSource::MaxSegments];	// 0x00698718
extern aiSteerSegment OtherSegments[aiSteerSource::MaxSegments];	// 0x00698BC0

static bool DebugRoadPath;                               // 0x00699345

inline const char *GetName(const aiRoad *road) { return road->Name; }
// The position on the map.
inline void SetFlat(Vector2 &out, const Vector3 &v)
{
	out.x = v.x;
	out.y = v.z;
}
inline void SetPlace(aiSteerSegment &segment, float x, float y, float radius)
{
	aiSteerPlace place;
	place.Center.Set(x, y);
	place.Direction.Set(1.0f, 0.0f);
	place.LeftRadius = radius;
	place.RightRadius = radius;
	segment.Place = place;
}

// 9 variants: one pair of loads after the call of Errorf (i and isect) is in the other order. Static helper of UpdateRoadPath
// (0x004C3380).
// The other road at an intersection.
// 0x004C3180
aiRoad *FindBoundingRoad(const aiRoad *isect, const aiRoad *road)
{
	aiRoad *found = 0;
	for (int i = 0; i < isect->NumNeighbors; i++) {
		aiRoad *neighbor = RAILNETWORK->GetRoad(isect->Neighbors[i]);
		if (neighbor != road && neighbor->Type != aiRoad::TYPE_FREEWAY) {
			if (found)
				Errorf("FindBoundingRoad - found >=2 bounding roads (%d %d)", RAILNETWORK->GetIndex(found), RAILNETWORK->GetIndex(neighbor));
			found = neighbor;
		}
	}
	return found;
}

// About 27 variants, 18 of 834 lines differ without the registers and stack offsets. What differs:
// - retail has the call of SetRoad for the freeway twice, here the compiler joins it with the one for roads and railroads (IsIntersection(),
//   other tests and an else with the two tests in it: no change)
// - the two loads for the center of the place (x and z of Target) are in the other order
// - the frame is 0x568, ours 0x560: retail has one dword more below the bool sameRoad (+0x10 of the frame, nothing uses it), so roads stands
//   4 bytes higher and the vectors after it 8 bytes. A variable of 4 bytes is missing that the compiler removed.
// FoundSegments and OtherSegments are static in steersource.cpp and would have to be shared.
// Looks for the next five roads and intersections on the way, and adds the spheres for them.
// 0x004C3380
bool aiSteerSourceChase::UpdateRoadPath()
{
	enum { MaxRoads = 5, NO_ROAD = 0xffff };

	mcRaceBase *race = RACEMGR->Race;
	aiSteerSource::Reset();
	if (DebugRoadPath) {
		Displayf("UpdateRoadPath -------------------------");
		Displayf("UpdateRoadPath - start point (%f,%f)", Position.x, Position.z);
		if (From)
			Displayf("UpdateRoadPath - dest isect %d, '%s'", RAILNETWORK->GetIndex(From), GetName(From));
		else
			Displayf("UpdateRoadPath - dest point (%f,%f)", Target.x, Target.z);
	}
	if (!HasTarget)
		return false;

	int i;
	aiSteerSegment shortcutSegment;
	unsigned short last;
	Vector2 target;
	if (From) {
		last = RAILNETWORK->GetIndex(From);
		target.x = From->Center.x;
		target.y = From->Center.y;
	} else {
		last = RAILNETWORK->GetRouter()->FindRoad(Target, false, false, FLT_MAX);
		SetFlat(target, Target);
	}
	if (last == NO_ROAD)
		return false;

	unsigned short first, second, third;
	bool found;
	if (Unknown500)
		found = RAILNETWORK->GetRouter()->FindFirstRoads(Position, last, first, second, third);
	else
		found = RAILNETWORK->GetRouter()->FindFirstRoads(Position, Direction, last, first, second, third);

	aiShortcut *shortcut = 0;
	if (LastShortcut) {
		int destination = LastShortcut->DestinationIntersection;
		Vector2 position;
		SetFlat(position, Position);
		float distance = RAILNETWORK->GetRoad(destination)->Center.Dist(position);
		if (destination == first || distance < RAILNETWORK->GetRoad(destination)->GetRadius() * 1.2f + 1.0f)
			LastShortcut = 0;
		shortcut = LastShortcut;
	} else if (NextShortcut && NextShortcut->SourceIntersection == first) {
		shortcut = NextShortcut;
	}
	LastShortcut = shortcut;
	if (shortcut) {
		first = shortcut->DestinationIntersection;
		found = RAILNETWORK->GetRouter()->FindNextRoads(first, last, second, third);
	}

	bool sameRoad = false;
	bool isThere = false;
	if (!found) {
		if (first == NO_ROAD)
			return false;
		aiRoad *road = RAILNETWORK->GetRoad(first);
		if (!road || road->Type == aiRoad::TYPE_INTERSECTION || From || shortcut)
			return false;
		Vector3 end(target.x, 0.0f, target.y);
		aiRoad *from = RAILNETWORK->FindNearestNeighbor(road, Position, false);
		aiRoad *to = RAILNETWORK->FindNearestNeighbor(road, end, false);
		if (from && from != to) {
			second = first;
			first = RAILNETWORK->GetIndex(from);
			third = RAILNETWORK->GetIndex(to);
			sameRoad = true;
		} else {
			isThere = true;
		}
	}

	if (!isThere) {
		bool isComplete = false;
		aiRoad *roads[MaxRoads];
		roads[0] = first != NO_ROAD ? RAILNETWORK->GetRoad(first) : 0;
		roads[1] = second != NO_ROAD ? RAILNETWORK->GetRoad(second) : 0;
		roads[2] = third != NO_ROAD ? RAILNETWORK->GetRoad(third) : 0;
		if (!roads[0]) {
			Errorf("routerReturn==true, but roadList[0]==NULL");
			return false;
		}
		if (!roads[1])
			roads[1] = 0;
		second = third;
		for (i = 3; i < MaxRoads; i++) {
			first = second;
			if (second != NO_ROAD && !sameRoad)
				second = RAILNETWORK->GetRouter()->FindNextRoad(second, last);
			else
				second = NO_ROAD;
			roads[i] = second != NO_ROAD ? RAILNETWORK->GetRoad(second) : 0;
			if (!roads[i])
				isComplete = true;
		}
		if (DebugRoadPath) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				Displayf("pre-PF UpdateRoadPath - path %d, road %d (%s)", i, RAILNETWORK->GetIndex(roads[i]), GetName(roads[i]));
			}
		}
		for (i = 0; i < MaxRoads; i++) {
			if (!roads[i])
				break;
			if (roads[i]->Type == aiRoad::TYPE_FREEWAY)
				roads[i] = 0;
		}

		bool hasTo = false;
		if (To) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				if (roads[i] == To && i < MaxRoads - 1) {
					roads[i + 1] = 0;
					hasTo = true;
				}
			}
			if (!hasTo) {
				aiSteerSegment segments[MaxSegments];
				aiPathFind pathFind;
				pathFind.Init(segments, FoundSegments, OtherSegments, MaxSegments);
				segments[0].SetRoad(From, -1.0f, false);
				int count = pathFind.CalcRoadList(From, To, -1.0f, false, 0, false, false);
				for (i = 0; i < MaxRoads; i++) {
					if (!roads[i])
						break;
					for (int j = 0; j < count; j++) {
						if (segments[j].GetRoad() == roads[i] && i < MaxRoads - 1)
							roads[i + 1] = 0;
					}
				}
			}
		}

		shortcutSegment.Clear();
		if (Unknown501 && !To) {
			for (i = 0; i < MaxRoads; i++) {
				if (!roads[i])
					break;
				if (roads[i]->Type == aiRoad::TYPE_INTERSECTION) {
					int index = RAILNETWORK->GetIndex(roads[i]);
					aiShortcut *shortcuts[5];
					int count = race->FindShortcuts(index, 5, shortcuts);
					for (int j = 0; j < count; j++) {
						if (shortcutSegment.GetShortcut())
							break;
						aiShortcut *candidate = shortcuts[j];
						if (IsShortcutWorth(target, roads[i], RAILNETWORK->GetRoad(candidate->DestinationIntersection), candidate->Length)) {
							if (shortcut && shortcut->DestinationIntersection == index) {
								Displayf("reject becuase of doubleback");
							} else {
								for (int k = i + 1; k < MaxRoads; k++)
									roads[k] = 0;
								shortcutSegment.SetShortcut(candidate);
							}
						}
					}
				}
			}
		}

		aiRoad *bounding = 0;
		if (roads[0] && roads[0]->Type == aiRoad::TYPE_ROAD && roads[1])
			bounding = FindBoundingRoad(roads[0], roads[1]);
		aiSteerSegment segment;
		if (bounding) {
			if (bounding->Type == aiRoad::TYPE_INTERSECTION)
				segment.SetRoad(bounding, -1.0f, false);
			else if (bounding->Type == aiRoad::TYPE_ROAD)
				segment.SetRoad(bounding);
			AddSegment(segment);
		}
		for (i = 0; i < MaxRoads; i++) {
			aiRoad *road = roads[i];
			if (!road || !HasRoom())
				break;
			if (i == 0 && shortcut) {
				aiRoad *source = RAILNETWORK->GetRoad(shortcut->SourceIntersection);
				AddIntersection(source, 0, -1.0f, false);
				AddIntersection(roads[0], shortcut, -1.0f, false);
			} else {
				if (road->Type == aiRoad::TYPE_INTERSECTION) {
					segment.SetRoad(road, -1.0f, false);
					if (!From && (i == MaxRoads - 1 || !roads[i + 1]) && last == RAILNETWORK->GetIndex(road)) {
						SetPlace(segment, Target.x, Target.z, 5.0f);
					}
				} else if (road->IsNode()) {
					segment.SetRoad(road);
				} else if (road->Type == aiRoad::TYPE_ROAD || road->Type == aiRoad::TYPE_RAILROAD) {
					segment.SetRoad(road);
				}
				if (DebugRoadPath)
					Displayf("AddSegment - '%s' %d", GetName(segment.GetRoad()), RAILNETWORK->GetIndex(segment.GetRoad()));
				AddSegment(segment);
			}
		}
		if (To) {
			if (isComplete && HasRoom() && !hasTo) {
				segment.SetRoad(To, -1.0f, false);
				AddSegment(segment);
			}
		} else if (shortcutSegment.GetShortcut()) {
			NextShortcut = shortcutSegment.GetShortcut();
			if (HasRoom()) {
				aiRoad *destination = RAILNETWORK->GetRoad(shortcutSegment.GetShortcut()->DestinationIntersection);
				AddIntersection(destination, shortcutSegment.GetShortcut(), -1.0f, false);
			}
		} else {
			NextShortcut = 0;
		}
	}

	if (NumSpheres == 0)
		aiSteerSource::Reset();
	if (HasRoom())
		AddTarget();
	bool isFound = false;
	if (NumSpheres > 0) {
		Start();
		FUN_004ac640(Position);
		isFound = true;
	}
	FUN_005c3560();
	return isFound;
}
