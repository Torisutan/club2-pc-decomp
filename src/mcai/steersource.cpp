#include "mcai/steersource.h"
#include "mcai/pathfind.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "core/output.h"

#include <string.h>

bool DebugSteerSource;	// 0x00698710, steersourcegraph.cpp uses it too
static aiSteerSegment FoundSegments[aiSteerSource::MaxSegments];	// 0x00698718
static aiSteerSegment OtherSegments[aiSteerSource::MaxSegments];	// 0x00698BC0

// 0x004AAAB0
void aiSteerSegment::Clear()
{
	Unknown00 = false;
	Type = TYPE_NONE;
	Road = 0;
	Speed = -1;
	Place.Clear();
	FirstSphere = 0xffff;
	NumSpheres = -1;
	CurrentSphere = -1;
}

// 0x004AAAF0
void aiSteerSegment::Copy(const aiSteerSegment &segment)
{
	Unknown00 = segment.Unknown00;
	Type = segment.Type;
	Road = segment.Road;
	Place = segment.Place;
	Speed = segment.Speed;
	FirstSphere = segment.FirstSphere;
	NumSpheres = segment.NumSpheres;
	CurrentSphere = segment.CurrentSphere;
}

// 0x004AAB40
void aiSteerSegment::SetRoad(aiRoad *road)
{
	Clear();
	Type = TYPE_ROAD;
	Road = road;
}

// 0x004AABF0
void aiSteerSegment::SetUnknownRoad()
{
	Clear();
	Type = TYPE_ROAD;
	Road = 0;
}

// 0x004AAC10
void aiSteerSegment::SetShortcut(aiShortcut *shortcut)
{
	Clear();
	Type = TYPE_SHORTCUT;
	Shortcut = shortcut;
}

// 0x004AAC30
void aiSteerSegment::Begin(int firstSphere)
{
	FirstSphere = firstSphere;
	CurrentSphere = -1;
	NumSpheres = 0;
}

// 0x004AAC50
void aiSteerSegment::AddSphere()
{
	NumSpheres++;
}

// 0x004AAC60
int aiSteerSegment::GetCurrent() const
{
	return NumSpheres > 0 && CurrentSphere >= 0 ? FirstSphere + CurrentSphere : -1;
}

// 0x004AAC80
bool aiSteerSegment::Advance()
{
	if (CurrentSphere < 0) {
		if (NumSpheres > 0) {
			CurrentSphere = 0;
			return true;
		}
	} else if (CurrentSphere < NumSpheres - 1) {
		CurrentSphere++;
		return true;
	}
	return false;
}

// 0x004AACB0
int aiSteerSource::FindRoads(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first)
{
	return PathFind->CalcRoadList(from, to, speed, unknown00, first, false, false);
}

// 0x004AACE0
bool aiSteerSource::HasRoom() const
{
	return Intersections[MaxIntersections - 1] == -1;
}

// 0x004AACF0
aiSteerSegment *aiSteerSource::GetCurrentSegment()
{
	return CurrentSegment >= 0 ? &Segments[CurrentSegment] : 0;
}

// 0x004AAD10
void aiSteerSource::RemoveFirstIntersection()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:RemoveFirstIntersection");
	int first = Intersections[1];
	int last = LastSegment;
	for (int i = first; i <= last; i++) {
		Segments[i - first] = Segments[i];
		Segments[i].Clear();
	}
	CurrentSegment -= first;
	LastSegment -= first;
	int offset = Intersections[1];
	for (int j = 0; j < MaxIntersections - 1; j++) {
		if (Intersections[j + 1] > 0)
			Intersections[j] = Intersections[j + 1] - offset;
		else
			Intersections[j] = -1;
	}
	Intersections[MaxIntersections - 1] = -1;
	NumIntersections--;
}

// Sets or clears flags of the nodes of a road.
// 0x004AAE00
void SetNodeFlags(const aiRoad *road, unsigned char flags, bool on)
{
	for (int i = 0; i < road->NumRails; i++) {
		aiRail *rail = RAILNETWORK->GetRail(road->Rails[i]);
		aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
		aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
		if (on) {
			start->Flags |= flags;
			end->Flags |= flags;
		} else {
			start->Flags &= ~flags;
			end->Flags &= ~flags;
		}
	}
}

// 0x004AAE70
aiRailNode *FindNextNode(const aiRoad *road, aiRailNode *node, int index)
{
	aiRailNode *next = node;
	int found = 0;
	int numRails = node->NumRails;
	for (int i = 0; i < numRails; i++) {
		if (found - 1 == index)
			break;
		aiRail *rail = RAILNETWORK->GetRail(node->FirstRail + i);
		if (rail->Road == RAILNETWORK->GetIndex(road)) {
			next = RAILNETWORK->GetNode(rail->EndNode);
			found++;
		}
	}
	return found - 1 == index ? next : 0;
}

// 0x004AAF40
aiRailNode *FindLastNode(const aiRoad *road, aiRailNode *node)
{
	aiRailNode *last = 0;
	while ((node = FindNextNode(road, node, 0)) != 0)
		last = node;
	return last;
}

// 0x004AAF80
bool FindNodesOnOtherEnd(aiRoad *road, int count, const unsigned short *nodes, unsigned short *others)
{
	int i, j;
	for (i = 0; i < count; i++)
		others[i] = RAILNETWORK->GetIndex(FindLastNode(road, RAILNETWORK->GetNode(nodes[i])));

	unsigned short ends[128];
	unsigned short starts[128];
	memset(ends, -1, sizeof(ends));
	memset(starts, -1, sizeof(starts));
	for (i = 0; i < road->NumRails; i++) {
		aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[i])->EndNode);
		node->Flags |= aiRailNode::FLAG_MARKED;
	}
	int numStarts = 0;
	for (i = 0; i < road->NumRails; i++) {
		aiRail *rail = RAILNETWORK->GetRail(road->Rails[i]);
		if (!(rail->Flags & aiRail::FLAG_SIDEWALK) && !(RAILNETWORK->GetNode(rail->StartNode)->Flags & aiRailNode::FLAG_MARKED))
			starts[numStarts++] = rail->StartNode;
	}
	for (i = 0; i < numStarts; i++) {
		ends[i] = RAILNETWORK->GetIndex(FindLastNode(road, RAILNETWORK->GetNode(starts[i])));
		if (ends[i] == 0xffff)
			Errorf("FindNodesOnOtherEnd - error 1, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
	}
	for (i = 0; i < numStarts; i++) {
		for (j = 0; j < count; j++) {
			if (nodes[j] == ends[i]) {
				if (others[j] != 0xffff)
					Errorf("FindNodesOnOtherEnd - error 2, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
				others[j] = starts[i];
			}
		}
	}
	bool missing = false;
	for (i = 0; i < numStarts; i++) {
		if (others[i] == 0xffff)
			missing = true;
	}
	if (missing)
		Warningf("FindNodesOnOtherEnd - warning 3, road '%s' (%d)", road->Name, RAILNETWORK->GetIndex(road));
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, false);
	return !missing;
}

// 0x004AB500
void RemoveNode(unsigned short *nodes, int count, int index)
{
	for (int i = index; i < count - 1; i++)
		nodes[i] = nodes[i + 1];
}

// 0x004AB5B0
aiSteerSegment::aiSteerSegment()
{
	Clear();
}

// 0x004AB5D0
void aiSteerSource::Reset()
{
	int i;
	for (i = 0; i < MaxSegments; i++)
		Segments[i].Clear();
	CurrentSegment = -1;
	LastSegment = -1;
	for (i = 0; i < MaxIntersections; i++)
		Intersections[i] = -1;
	NumIntersections = 0;
	for (i = 0; i < MaxSpheres; i++)
		Spheres[i].Clear();
	FirstSphere = 0;
	NumSpheres = 0;
}

// 0x004AB6B0
aiSteerSphere *aiSteerSource::GetCurSS()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:GetCurSS - %d", NumSpheres);
	aiSteerSegment *segment = GetCurrentSegment();
	if (segment) {
		int sphere = segment->GetCurrent();
		if (sphere >= 0)
			return &Spheres[sphere];
	}
	return 0;
}

// 0x004AB710
bool aiSteerSource::AdvanceSS()
{
	if (DebugSteerSource)
		Displayf("aiSteerSource:AdvanceSS - %d", NumSpheres);
	aiSteerSegment *segment;
	while ((segment = GetCurrentSegment()) != 0) {
		if (segment->Advance()) {
			FirstSphere++;
			NumSpheres--;
			return true;
		}
		AdvanceSegment();
	}
	return false;
}

// 0x004AB9C0
void aiSteerSource::AddIntersectionSphere(int segment)
{
	aiSteerSegment &s = Segments[segment];
	aiSteerSphere sphere;
	sphere.Set(s.Place, s.GetSpeed(), s.Unknown00 != 0, 0);
	AddSphere(segment, sphere);
}

// 0x004ABA60
void aiSteerSource::AddShortcutSpheres(int segment)
{
	if (DebugSteerSource)
		Displayf("  - shortcut");
	aiShortcut *shortcut = Segments[segment].GetShortcut();
	for (int i = 1; i < shortcut->NumPoints; i++) {
		if (NumSpheres >= MaxSpheres)
			break;
		aiSteerSphere sphere;
		sphere.Set(shortcut->Points[i].Position, shortcut->Points[i].Radius, shortcut->Points[i].Speed, shortcut->Points[i].Unknown00, 2);
		AddSphere(segment, sphere);
	}
}

// 0x004AC2D0
void aiSteerSource::AddSpheresBetween(int segment, bool skipFirst, bool sort, const Vector2 &position, aiRoad *previous, aiRoad *road,
	aiRoad *next, float speed)
{
	unsigned short from[12];
	unsigned short to[12];
	int numFrom = FindSharedNodes(previous, road, from, 12);
	int numTo = FindSharedNodes(road, next, to, 12);
	AddRoadSpheres(segment, road, skipFirst, false, sort, position, numFrom, from, numTo, to, speed);
}

// 0x004AC410
void aiSteerSource::AddFreewaySpheres(int segment, bool skipFirst, aiRoad *road, const aiSteerPlace &place)
{
	int i;
	int count;
	for (i = 0, count = 0; i < road->NumNeighbors && count < 2; i++) {
		if (RAILNETWORK->GetRoad(road->Neighbors[i])->Type == aiRoad::TYPE_FREEWAY)
			count++;
	}
	if (count > 2) {
		Errorf("unhandled freeway, too many neighbors");
		return;
	}
	if (count < 2) {
		Errorf("unhandled freeway, too few neighbors");
		return;
	}
	aiRoad *neighbors[2];
	int j;
	for (i = 0, j = 0; i < road->NumNeighbors && j < 2; i++) {
		neighbors[j] = RAILNETWORK->GetRoad(road->Neighbors[i]);
		if (neighbors[j]->Type == aiRoad::TYPE_FREEWAY)
			j++;
	}
	if (j == 2)
		AddSpheresBetween(segment, skipFirst, true, place.Center, neighbors[0], road, neighbors[1], -1.0f);
}

// 0x004AC510
aiSteerSource::aiSteerSource()
{
#line 200 "steersource.cpp"
	PathFind = NEW aiPathFind;
	PathFind->Init(Segments, FoundSegments, OtherSegments, MaxSegments);
	Reset();
}

// 0x004AC590
aiSteerSource::~aiSteerSource()
{
	delete PathFind;
}

// 0x004AC5C0
void aiSteerSource::Start()
{
	if (CurrentSegment < 0 && LastSegment >= 0) {
		CurrentSegment = 0;
		Segments[0].Advance();
		while (Segments[CurrentSegment].GetCurrent() < 0) {
			if (CurrentSegment >= LastSegment)
				break;
			AdvanceSegment();
			Segments[CurrentSegment].Advance();
		}
	}
}

// 0x004AC980
void aiSteerSource::AddIntersection(aiRoad *road, aiShortcut *shortcut, float speed, bool unknown00)
{
	if (shortcut) {
		LastSegment++;
		Segments[LastSegment].SetShortcut(shortcut);
		LastSegment++;
		if (road)
			Segments[LastSegment].SetRoad(road, speed, unknown00);
		else
			Segments[LastSegment].SetUnknownRoad();
		Intersections[NumIntersections] = LastSegment;
	} else if (NumIntersections > 0) {
		aiRoad *from = Segments[Intersections[NumIntersections - 1]].GetRoad();
		Intersections[NumIntersections] = FindRoads(from, road, speed, unknown00, LastSegment);
		LastSegment = Intersections[NumIntersections];
	} else {
		if (road)
			Segments[0].SetRoad(road, speed, unknown00);
		else
			Segments[0].SetUnknownRoad();
		Intersections[0] = 0;
		CurrentSegment = 0;
		LastSegment = 0;
	}
	NumIntersections++;
	if (NumIntersections == 1) {
		AddSpheresForSegment(0, false, speed);
		Segments[0].Advance();
	} else {
		int first = Intersections[NumIntersections - 2] + 1;
		for (int i = first; i <= LastSegment; i++) {
			bool skipFirst = i == first && Segments[i - 1].GetRoad() && Segments[i - 1].GetRoad()->Type == aiRoad::TYPE_INTERSECTION;
			AddSpheresForSegment(i, skipFirst, speed);
		}
	}
	if (NumIntersections == 2 && (Segments[0].Type != aiSteerSegment::TYPE_ROAD || !Segments[0].Road)) {
		AdvanceSegment();
		if (!Segments[CurrentSegment].Advance()) {
			AdvanceSegment();
			Segments[CurrentSegment].Advance();
		}
	}
}
