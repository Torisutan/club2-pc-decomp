// Not exact: functions of src/mcai/steersource.cpp. SetRoad differs by the order of two instructions, AdvanceSegment by a 1 that
// retail keeps in a register, AddSphere by the place of the locals (two calls are not expanded that are in retail).
// Those without a number of variants are first versions: they follow the disassembly.
#include "mcai/steersource.h"
#include "mcai/railnetwork.h"
#include "mcai/shortcut.h"
#include "core/output.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

#include <float.h>
#include <string.h>

void SetNodeFlags(const aiRoad *road, unsigned char flags, bool on);
aiRailNode *FindLastNode(const aiRoad *road, aiRailNode *node);
void RemoveNode(unsigned short *nodes, int count, int index);

// 0x004AAB60
void aiSteerSegment::SetRoad(aiRoad *road, float speed, bool unknown00)
{
	Clear();
	Type = TYPE_ROAD;
	Road = road;
	if (road)
		Place.Set(road->Center, road->Direction, road->LeftRadius, road->RightRadius);
	else
		Place.Clear();
	Unknown00 = unknown00;
	Speed = PackSpeed(speed);
}

// 14 lines: retail has 1 in dl and the type in bl. One variant with the type as a local: no change.
// Round 9: 2 variants (IsNode(), GetRoad()): no change.
// 0x004AB660
void aiSteerSource::AdvanceSegment()
{
	if (CurrentSegment < LastSegment) {
		CurrentSegment++;
		aiSteerSegment *segment = GetCurrentSegment();
		if (segment->Type == aiSteerSegment::TYPE_ROAD
			&& (!segment->Road || segment->Road->Type == aiRoad::TYPE_INTERSECTION || segment->Road->Type == aiRoad::TYPE_FREEWAY))
			RemoveFirstIntersection();
	} else
		CurrentSegment = -1;
}

// 0x004AB780
void aiSteerSource::AddSphere(int segment, const aiSteerSphere &sphere)
{
	int end = FirstSphere;
	if (NumSpheres) {
		end += NumSpheres;
		if (NumSpheres > 0) {
			aiSteerSphere &last = Spheres[end - 1];
			float distance = last.GetPlace().Center.Dist2(sphere.GetPlace().Center);
			if (distance < 8.0f * 8.0f)
				return;
			// One in the middle if it is too far.
			if (distance > 1000.0f * 1000.0f) {
				aiSteerSphere middle;
				Vector2 center;
				center.Average(last.GetPlace().Center, sphere.GetPlace().Center);
				middle.Set(center, Min(last.GetPlace().LeftRadius, sphere.GetPlace().LeftRadius), last.GetSpeed(), false, sphere.Type);
				middle.Unknown1B = last.GetUnknown1B();
				Spheres[end].Copy(middle);
				NumSpheres++;
				Segments[segment].AddSphere();
				end++;
			}
		}
	}
	Spheres[end].Copy(sphere);
	NumSpheres++;
	Segments[segment].AddSphere();
}

// How two rails touch: the node that both have, or -1.
static inline int GetSharedNode(const aiRail *a, const aiRail *b)
{
	if (a->StartNode == b->StartNode || a->StartNode == b->EndNode)
		return a->StartNode;
	if (a->EndNode == b->StartNode || a->EndNode == b->EndNode)
		return a->EndNode;
	return -1;
}

// The distance on the ground, squared.
static inline float FlatDist2(const Vector3 &a, const Vector3 &b)
{
	float dx = a.x - b.x;
	float dz = a.z - b.z;
	return dx * dx + dz * dz;
}

// The nodes that are on both roads.
// 4 variants, 103 lines: nearly all registers; retail has count in edi and i in edx, we have count in eax.
// 0x004AB2E0
int FindSharedNodes(const aiRoad *a, const aiRoad *b, unsigned short *nodes, int maxNodes)
{
	int count = 0;
	for (int i = 0; i < a->NumRails; i++) {
		aiRail *railA = RAILNETWORK->GetRail(a->Rails[i]);
		if (railA->Flags & aiRail::FLAG_SIDEWALK)
			continue;
		for (int j = 0; j < b->NumRails; j++) {
			if (count == maxNodes)
				return count;
			aiRail *railB = RAILNETWORK->GetRail(b->Rails[j]);
			if (railB->Flags & aiRail::FLAG_SIDEWALK)
				continue;
			int node = GetSharedNode(railA, railB);
			if (node > 0) {
				bool found = false;
				for (int k = 0; k < count && !found; k++) {
					if (nodes[k] == node)
						found = true;
				}
				if (!found)
					nodes[count++] = node;
			}
		}
	}
	return count;
}

// Looks for a way over the marked nodes. Returns its number of rails, or -1.
// 10 variants, 39 lines: found declared after firstRail and next with ?: brought it from 81 to 39. Left: eax and ecx swapped at the start
// and in the counter.
// 0x004AB3E0
int FindNodePath(unsigned short node, const unsigned short *ends, int numEnds, unsigned short *path, int maxNodes)
{
	path[0] = node;
	aiRailNode *start = RAILNETWORK->GetNode(node);
	int numRails = start->NumRails;
	unsigned short firstRail = start->FirstRail;
	bool found = false;
	for (unsigned short i = 0; i < numRails; i++) {
		aiRail *rail = RAILNETWORK->GetRail((unsigned short)(firstRail + i));
		unsigned short next = rail->StartNode == path[0] ? rail->EndNode : rail->StartNode;
		if (!(rail->Flags & aiRail::FLAG_SIDEWALK) && RAILNETWORK->GetNode(next)->Flags & aiRailNode::FLAG_MARKED) {
			for (unsigned short j = 0; j < numEnds && !found; j++) {
				if (ends[j] == next)
					found = true;
			}
			if (found) {
				path[1] = next;
				return 1;
			}
			if (maxNodes <= 1)
				return -1;
			int length = FindNodePath(next, ends, numEnds, path + 1, maxNodes - 1);
			if (length > 0)
				return length + 1;
		}
	}
	return -1;
}

// Follows the rails from one end of a road to the other and puts a sphere around the nodes that are side by side.
// 0x004ABB50
void aiSteerSource::AddSpheresFromSrcNodesToDestNodes(int segment, bool skipFirst, bool singleRail, const aiRoad *road,
	const unsigned short *from, int numFrom, const unsigned short *to, int numTo, float speed)
{
	unsigned short paths[12][16];
	int lengths[12];
	int numFound = 0;
	int i, j;
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, true);
	for (i = 0; i < numFrom; i++) {
		lengths[numFound] = FindNodePath(from[i], to, numTo, paths[numFound], 16);
		if (lengths[numFound] > 0)
			numFound++;
	}
	for (i = 0; i < numTo; i++) {
		int length = FindNodePath(to[i], from, numFrom, paths[numFound], 16);
		lengths[numFound] = length;
		if (length > 0) {
			for (j = 0; j < (length + 1) / 2; j++) {
				unsigned short node = paths[numFound][j];
				paths[numFound][j] = paths[numFound][length - j];
				paths[numFound][length - j] = node;
			}
			numFound++;
		}
	}
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, false);

	bool allMultiRail = true;
	for (i = 0; i < numFound && allMultiRail; i++) {
		if (lengths[i] == 1)
			allMultiRail = false;
	}
	if (!allMultiRail && !singleRail)
		return;
	if (DebugSteerSource)
		Displayf("numFound %d, allMultiRail", numFound);

	int length = 0;
	for (i = 0; i < numFound; i++) {
		if (i == 0 || lengths[i] < length)
			length = lengths[i];
	}
	for (int k = 0; k < length; k++) {
		Vector2 positions[12];
		Vector2 center;
		center.Zero();
		int count = 0;
		float maxDist = 0.0f;
		bool same = false;
		for (i = 0; i < numFound; i++) {
			if (lengths[i] != length)
				continue;
			int node = paths[i][k];
			const Vector3 &position = RAILNETWORK->GetNode(node)->Position;
			positions[count].Set(position.x, position.z);
			count++;
			center.x += positions[count - 1].x;
			center.y += positions[count - 1].y;
			for (j = 0; j < numFound; j++) {
				if (i != j && lengths[j] == length) {
					maxDist = Max(maxDist, RAILNETWORK->GetNode(node)->Position.Dist(RAILNETWORK->GetNode(paths[j][k])->Position));
					if (node == paths[j][k])
						same = true;
				}
			}
		}
		float radius;
		if (count == 1)
			radius = 7.0f;
		else {
			radius = (1.0f / (count - 1) + 1.0f) * maxDist * 0.707107f;
			if (maxDist < 0.01f && !same) {
				Errorf("aiSteerSource:AddSpheresFromSrcNodesToDestNodes");
				Errorf("  - maxDist very small (%f), road %d ('%s')", maxDist, RAILNETWORK->GetIndex(road), road->Name);
			}
		}
		radius = radius * 0.92f - 1.1f;
		radius = Max(radius, count * 3.0f + 2.0f);
		if (count > 0 && (!skipFirst || k > 0)) {
			aiSteerSphere sphere;
			float inverse = 1.0f / count;
			center.x *= inverse;
			center.y *= inverse;
			sphere.Set(center, radius, speed, false, road->Type == aiRoad::TYPE_ROAD ? 1 : 3);
			AddSphere(segment, sphere);
		}
	}
}

// 10 variants, 64 lines: everything is equal up to the first call of AddSpheresFromSrcNodesToDestNodes. Our compiler joins the end of
// the first two calls, retail the end of the first and the last.
// Round 9, 15 more (return in each branch, singleRail assigned, direction.Dot(node), named vectors, one call at the end): none better.
// 0x004AC030
void aiSteerSource::AddRoadSpheres(int segment, aiRoad *road, bool skipFirst, bool singleRail, bool sort, const Vector2 &position,
	int &numFrom, unsigned short *from, int &numTo, unsigned short *to, float speed)
{
	if (sort) {
		Vector3 position3;
		position3.x = position.x;
		position3.y = 0.0f;
		position3.z = position.y;
		int nearest = -1;
		int nearestList = -1;
		float nearestDistance = 0.0f;
		int i;
		for (i = 0; i < numFrom; i++) {
			float distance = FlatDist2(RAILNETWORK->GetNode(from[i])->Position, position3);
			if (nearest < 0 || nearestDistance > distance) {
				nearestDistance = distance;
				nearest = from[i];
				nearestList = 0;
			}
		}
		for (i = 0; i < numTo; i++) {
			float distance = FlatDist2(RAILNETWORK->GetNode(to[i])->Position, position3);
			if (nearest < 0 || nearestDistance > distance) {
				nearestDistance = distance;
				nearest = to[i];
				nearestList = 1;
			}
		}
		const Vector3 &direction = RAILNETWORK->GetNode(nearest)->Direction;
		if (nearestList == 0) {
			for (i = 0; i < numFrom; i++) {
				if (RAILNETWORK->GetNode(from[i])->Direction.Dot(direction) < 0.8f) {
					RemoveNode(from, numFrom, i);
					numFrom--;
					i--;
				}
			}
			AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, false, road, from, numFrom, to, numTo, speed);
		} else {
			for (i = 0; i < numTo; i++) {
				if (RAILNETWORK->GetNode(to[i])->Direction.Dot(direction) < 0.8f) {
					RemoveNode(to, numTo, i);
					numTo--;
					i--;
				}
			}
			AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, false, road, to, numTo, from, numFrom, speed);
		}
	} else
		AddSpheresFromSrcNodesToDestNodes(segment, skipFirst, singleRail, road, from, numFrom, to, numTo, speed);
}

// Exact once AddRoadSpheres stands before it: the compiler then knows that it does not keep the addresses of the two numbers.
// 0x004AC350
void aiSteerSource::AddFirstSpheres(int segment, aiRoad *road, aiRoad *next, float speed)
{
	unsigned short from[12];
	unsigned short to[12];
	int numTo = FindSharedNodes(road, next, to, 12);
	int numFrom = numTo;
	if (!FindNodesOnOtherEnd(road, numTo, to, from)) {
		for (int i = 0; i < numFrom; i++) {
			if (from[i] == 0xffff) {
				RemoveNode(from, numFrom, i);
				numFrom--;
				i--;
			}
		}
	}
	Vector2 position;
	position.Set(0.0f, 0.0f);
	AddRoadSpheres(segment, road, false, true, false, position, numFrom, from, numTo, to, speed);
}

// 0x004AC640
void aiSteerSource::FUN_004ac640(const Vector3 &position)
{
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	int i = 0;
	while (i < NumSpheres - 1) {
		aiSteerPlace place = Spheres[i].GetPlace();
		Vector3 start;
		start.Set(place.Center.x, 0.0f, place.Center.y);
		int next = i + 1;
		aiSteerPlace nextPlace = Spheres[next].GetPlace();
		Vector3 dir;
		dir.Set(nextPlace.Center.x - place.Center.x, 0.0f, nextPlace.Center.y - place.Center.y);
		float distance = FUN_00610790(start, dir, position);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
		i = next;
	}
	for (; nearest > 0; nearest--)
		AdvanceSS();
	GetCurSS()->Unknown1B = true;
}

// 0x004AC7E0
void aiSteerSource::AddSpheresForSegment(int index, bool skipFirst, float speed)
{
	if (DebugSteerSource)
		Displayf("AddSpheresForSegment - seg %d, numSS %d", index, NumSpheres);
	aiSteerSegment &segment = Segments[index];
	segment.Begin(FirstSphere + NumSpheres);
	if (segment.Type == aiSteerSegment::TYPE_SHORTCUT) {
		AddShortcutSpheres(index);
		return;
	}
	aiRoad *road = segment.GetRoad();
	if (!road) {
		if (DebugSteerSource)
			Displayf("aiStateDrive:AddSpheresForSegment - phantom intersection");
		return;
	}
	if (DebugSteerSource)
		Displayf("  - road %s", road->Name);
	if (road->Type == aiRoad::TYPE_INTERSECTION)
		AddIntersectionSphere(index);
	else if (road->Type == aiRoad::TYPE_ROAD) {
		aiRoad *next = Segments[index + 1].GetRoad();
		if (index > 0) {
			aiRoad *previous = Segments[index - 1].GetRoad();
			if (previous) {
				Vector2 position;
				position.Zero();
				AddSpheresBetween(index, skipFirst, false, position, previous, road, next, speed);
				return;
			}
		}
		AddFirstSpheres(index, road, next, speed);
	} else if (road->Type == aiRoad::TYPE_FREEWAY)
		AddFreewaySpheres(index, skipFirst, road, Spheres[NumSpheres - 1].GetPlace());
	else
		Quitf("aiStateDrive::AddSpheresForSegment - unknown road type");
}

// 0x004ACB80
void aiSteerSource::AddSegment(const aiSteerSegment &segment)
{
	if (segment.Type == aiSteerSegment::TYPE_SHORTCUT)
		return;
	aiRoad *road = segment.GetRoad();
	aiRoad *last = LastSegment >= 0 ? Segments[LastSegment].GetRoad() : 0;
	aiRoad *beforeLast = LastSegment >= 1 ? Segments[LastSegment - 1].GetRoad() : 0;
	LastSegment++;
	if (LastSegment == 0) {
		if (road->Type != aiRoad::TYPE_INTERSECTION) {
			Segments[0].SetUnknownRoad();
			Intersections[NumIntersections] = LastSegment;
			LastSegment = 1;
			NumIntersections++;
		} else {
			Intersections[NumIntersections] = LastSegment;
			NumIntersections++;
		}
	} else if (road->Type == aiRoad::TYPE_INTERSECTION) {
		Intersections[NumIntersections] = LastSegment;
		NumIntersections++;
	}
	Segments[LastSegment].Copy(segment);
	if (last) {
		if (last->Type == aiRoad::TYPE_ROAD)
			AddSpheresForSegment(LastSegment - 1, beforeLast ? beforeLast->Type == aiRoad::TYPE_INTERSECTION : false, 250.0f * MPH);
		else if (last->Type == aiRoad::TYPE_FREEWAY)
			AddSpheresForSegment(LastSegment - 1, beforeLast ? beforeLast->Type == aiRoad::TYPE_INTERSECTION : false, 250.0f * MPH);
	}
	if (road->Type == aiRoad::TYPE_INTERSECTION)
		AddSpheresForSegment(LastSegment, last ? last->Type == aiRoad::TYPE_INTERSECTION : false, 250.0f * MPH);
}
