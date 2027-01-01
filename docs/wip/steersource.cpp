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

// About 28 variants, 4 of 190 lines differ (147 before): the frame is right. Only in center.x retail loads last.x after both places are copied, ours
// loads sphere.x before the second copy. With (b.x + a.x) in Average the order is right, but the two copies change their place on the stack.
// `end` with ?: and not two nested tests, and `last` only in the inner block, brought the most.
// 0x004AB780
void aiSteerSource::AddSphere(int segment, const aiSteerSphere &sphere)
{
	int end = NumSpheres ? FirstSphere + NumSpheres : FirstSphere;
	if (NumSpheres > 0) {
		float distance = Spheres[end - 1].GetPlace().Center.Dist2(sphere.GetPlace().Center);
		if (distance < 8.0f * 8.0f)
			return;
		// One in the middle if it is too far.
		if (distance > 1000.0f * 1000.0f) {
			const aiSteerSphere &last = Spheres[end - 1];
			aiSteerSphere middle;
			Vector2 center;
			center.Average(last.GetPlace().Center, sphere.GetPlace().Center);
			float radius = Min(last.GetPlace().LeftRadius, sphere.GetPlace().LeftRadius);
			middle.Set(center, radius, last.GetSpeed(), false, sphere.Type);
			middle.Unknown1B = last.GetUnknown1B();
			Spheres[end].Copy(middle);
			NumSpheres++;
			end++;
			Segments[segment].AddSphere();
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
// 12 variants, 103 lines, 11 without the registers: retail has count in edi and i in edx, we have count in eax. Nested ifs, other places of the
// declarations, the shared node worked out in place: no change.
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
// 13 variants, 34 lines: found declared after firstRail and next with ?: brought it from 81 to 39, GetNode written twice to 34. Left: retail stores
// firstRail after found and i and has numRails in edi, so the zero and the counter are in ecx, ours in eax.
// 0x004AB3E0
int FindNodePath(unsigned short node, const unsigned short *ends, int numEnds, unsigned short *path, int maxNodes)
{
	path[0] = node;
	int numRails = RAILNETWORK->GetNode(node)->NumRails;
	unsigned short firstRail = RAILNETWORK->GetNode(node)->FirstRail;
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

inline const char *GetName(const aiRoad *road) { return road->Name; }
// About 28 variants, 6 of 421 lines differ: the three loads of the first position for the distance are [ecx+edx], retail has [edx+ecx].
// No change from: references for one or both positions, a local for the distance, Nodes[node], Subtract and Mag.
// Needed: a local for the node in each FindNodePath loop, lengths[numFound] in the condition of the swap loop, `count = 0` in the for.
// Follows the rails from one end of a road to the other and puts a sphere around the nodes that are side by side.
// 0x004ABB50
void aiSteerSource::AddSpheresFromSrcNodesToDestNodes(int segment, bool skipFirst, bool singleRail, const aiRoad *road,
	const unsigned short *from, int numFrom, const unsigned short *to, int numTo, float speed)
{
	unsigned short paths[12][16];
	int lengths[12];
	int i, j;
	SetNodeFlags(road, aiRailNode::FLAG_MARKED, true);
	int numFound = 0;
	for (i = 0; i < numFrom; i++) {
		lengths[numFound] = FindNodePath(from[i], to, numTo, paths[numFound], 16);
		if (lengths[numFound] > 0)
			numFound++;
	}
	for (i = 0; i < numTo; i++) {
		unsigned short *path = paths[numFound];
		int length = FindNodePath(to[i], from, numFrom, path, 16);
		lengths[numFound] = length;
		if (length > 0) {
			for (int j = 0; j < (lengths[numFound] + 1) / 2; j++) {
				unsigned short node = path[j];
				path[j] = path[length - j];
				path[length - j] = node;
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
	for (i = 0; i < length; i++) {
		bool same = false;
		float maxDist = 0.0f;
		Vector2 center;
		center.Zero();
		Vector2 positions[12];
		int count;
		for (j = 0, count = 0; j < numFound; j++) {
			if (lengths[j] != length)
				continue;
			unsigned short node = paths[j][i];
			positions[count].x = RAILNETWORK->GetNode(node)->Position.x;
			positions[count].y = RAILNETWORK->GetNode(node)->Position.z;
			center.Add(positions[count]);
			count++;
			for (int k = 0; k < numFound; k++) {
				if (j != k && lengths[k] == length) {
					unsigned short other = paths[k][i];
					maxDist = Max(maxDist, RAILNETWORK->GetNode(node)->Position.Dist(RAILNETWORK->GetNode(other)->Position));
					if (node == other)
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
				Errorf("  - maxDist very small (%f), road %d ('%s')", maxDist, RAILNETWORK->GetIndex(road), GetName(road));
			}
		}
		radius = radius * 0.92f - 1.1f;
		float numNodes = (float)count;
		radius = Max(radius, numNodes * 3.0f + 2.0f);
		if (count > 0 && (!skipFirst || i > 0)) {
			aiSteerSphere sphere;
			center.Scale(1.0f / numNodes);
			if (road->Type == aiRoad::TYPE_ROAD)
				sphere.Set(center, radius, speed, false, 1);
			else
				sphere.Set(center, radius, speed, false, 3);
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
