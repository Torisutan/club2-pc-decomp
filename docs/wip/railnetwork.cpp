// The rest of src/mcai/railnetwork.cpp.
#include "mcai/railnetwork.h"

#include <float.h>
#include <math.h>

#include "core/output.h"

static float FreewayCurveLimit = 20.1168f;               // 0x00662D84, 45 mph
static float FreewayLimit = 33.528f;                     // 0x00662D88, 75 mph
static float RoadCurveLimit = 8.9408f;                   // 0x00662D8C, 20 mph
static float RoadLimit = 20.1168f;                       // 0x00662D90, 45 mph

float GetSpeedLimit(float curvature, float curveLimit, float limit);	// 0x004F9CA0, static in src/

// Not exact: 10 versions. Retail works out the y of the differences only where the distance is 3D: probably position.Dist2(start) and Dist2(end), as in
// 0x004FA0F0 (not tried). Ours unrolls the inner loop, retail does not; the code of 0x004FA0F0 is in it.
// 0x004F9EE0
int aiRailNetwork::FindRail(const Vector3 &position)
{
	int nearest = -1;
	float nearestDistance2 = FLT_MAX;
	unsigned short roads[8];
	int numRoads = Router->FindRoads(position, roads, 8);
	for (int i = 0; i < numRoads; i++) {
		const aiRoad *road = &Roads[roads[i]];
		int numRails = road->NumRails;
		for (int j = 0; j < numRails; j++) {
			int index = road->Rails[j];
			const aiRail *rail = &Rails[index];
			const Vector3 &start = Nodes[rail->StartNode].Position;
			const Vector3 &end = Nodes[rail->EndNode].Position;
			Vector3 direction;
			direction.Subtract(end, start);
			Vector3 fromStart;
			fromStart.Subtract(position, start);
			float distance2;
			if (fromStart.FlatDot(direction) < 0.0f) {
				distance2 = fromStart.Mag2();
			} else {
				Vector3 fromEnd;
				fromEnd.Subtract(position, end);
				if (fromEnd.FlatDot(direction) > 0.0f) {
					distance2 = fromEnd.Mag2();
				} else {
					direction.InvScale(rail->Length * 0.1f);
					float side = fromStart.x * direction.z - fromStart.z * direction.x;
					distance2 = side * side;
				}
			}
			if (distance2 < nearestDistance2) {
				nearestDistance2 = distance2;
				nearest = index;
			}
		}
	}
	return nearest;
}

// Not exact: 10 versions. The order of the x87 stack in the two products is different.
// 0x004FA0F0
float aiRailNetwork::GetDistance(int index, const Vector3 &position)
{
	const aiRail *rail = &Rails[index];
	const Vector3 &start = Nodes[rail->StartNode].Position;
	const Vector3 &end = Nodes[rail->EndNode].Position;
	Vector3 direction;
	direction.Subtract(end, start);
	Vector3 fromStart;
	fromStart.Subtract(position, start);
	if (fromStart.FlatDot(direction) < 0.0f)
		return position.Dist2(start);
	Vector3 fromEnd;
	fromEnd.Subtract(position, end);
	if (fromEnd.FlatDot(direction) > 0.0f)
		return position.Dist(end);
	direction.InvScale(rail->Length * 0.1f);
	return direction.CrossY(fromStart);
}

// Not exact: 8 versions. Retail keeps the start direction's z on the x87 stack and x in memory, ours the reverse.
// 0x004FA680
void aiRailNetwork::GetCurve(const aiRail *rail, Vector3 &a, Vector3 &b)
{
	const aiRailNode *start = RAILNETWORK->GetNode(rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(rail->EndNode);
	float length = rail->Length * 0.1f;
	Vector3 startDirection;
	startDirection.Scale(start->Direction, length);
	Vector3 endDirection;
	endDirection.Scale(end->Direction, length);
	a.x = start->Position.x * 2.0f - end->Position.x * 2.0f + endDirection.x + startDirection.x;
	a.y = start->Position.y * 2.0f - end->Position.y * 2.0f + endDirection.y + startDirection.y;
	a.z = start->Position.z * 2.0f - end->Position.z * 2.0f + endDirection.z + startDirection.z;
	b.x = end->Position.x * 3.0f - start->Position.x * 3.0f - startDirection.x * 2.0f - endDirection.x;
	b.y = end->Position.y * 3.0f - start->Position.y * 3.0f - startDirection.y * 2.0f - endDirection.y;
	b.z = end->Position.z * 3.0f - start->Position.z * 3.0f - startDirection.z * 2.0f - endDirection.z;
}

// Not exact: 9 versions. Only the stack places of the locals of the second loop are different.
// 0x004FA800
void aiRailNetwork::InitRails()
{
	for (int i = 0; i < NumRails; i++) {
		const aiRailNode *start = GetNode(Rails[i].StartNode);
		const aiRailNode *end = GetNode(Rails[i].EndNode);
		Rails[i].Length = start->Position.Dist(end->Position) * 10.0f;
		if (Rails[i].Length > 0) {
			float curvature = (1.0f - start->Direction.Dot(end->Direction)) / (Rails[i].Length * 0.2f);
			if (GetRoad(Rails[i].Road)->Type == aiRoad::TYPE_FREEWAY)
				Rails[i].SpeedLimit = GetSpeedLimit(curvature, FreewayCurveLimit, FreewayLimit) * 10.0f;
			else
				Rails[i].SpeedLimit = GetSpeedLimit(curvature, RoadCurveLimit, RoadLimit) * 10.0f;
		} else {
			Warningf("Length of Rail %d is Very Small, Fix it ", i);
			Rails[i].SpeedLimit = 0;
		}
		if (fabsf(start->Direction.y) < 0.1f && fabsf(end->Direction.y) < 0.1f && fabsf(start->Position.y - end->Position.y) < 0.1f)
			Rails[i].Flags |= aiRail::FLAG_FLAT;
	}
	for (i = 0; i < NumRoads; i++) {
		float limit = RoadLimit;
		float curveLimit = RoadCurveLimit;
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type == aiRoad::TYPE_FREEWAY) {
			curveLimit = FreewayCurveLimit;
			limit = FreewayLimit;
		} else {
			bool nearFreeway = false;
			int count = road->NumNeighbors;
			for (int j = 0; j < count; j++) {
				if (GetRoad(road->Neighbors[j])->Type == aiRoad::TYPE_FREEWAY)
					nearFreeway = true;
			}
			if (nearFreeway) {
				curveLimit = (RoadCurveLimit + FreewayCurveLimit) * 0.5f;
				limit = (RoadLimit + FreewayLimit) * 0.5f;
			}
		}
		SetSpeedLimits(road, curveLimit, limit);
	}
}

// EXACT with 0x004FA0F0 in front of it as here (the compiler knows what a function above it changes), 50 lines differ without it:
// it moves to src/ with that function. What did it: index is an unsigned short, as in the list of the road.
// 0x004FA440
float aiRailNetwork::GetDistance(const aiRoad *road, const Vector3 &position, bool sidewalks)
{
	float nearest = FLT_MAX;
	int count = road->NumRails;
	for (int i = 0; i < count; i++) {
		unsigned short index = road->Rails[i];
		const aiRail *rail = RAILNETWORK->GetRail(index);
		if (rail->Flags & aiRail::FLAG_SIDEWALK && !sidewalks)
			continue;
		float distance = GetDistance(index, position);
		if (distance < nearest)
			nearest = distance;
	}
	return nearest;
}

// EXACT when 0x004FA440 is in front of it as here, 2 versions; it moves to src/ with that function.
// 0x004FA4C0
aiRoad *aiRailNetwork::FindNearestNeighbor(const aiRoad *road, const Vector3 &position, bool sidewalks)
{
	float nearestDistance = FLT_MAX;
	aiRoad *nearest = 0;
	int count = road->NumNeighbors;
	for (int i = 0; i < count; i++) {
		aiRoad *neighbor = GetRoad(road->Neighbors[i]);
		float distance = GetDistance(neighbor, position, sidewalks);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = neighbor;
		}
	}
	return nearest;
}
