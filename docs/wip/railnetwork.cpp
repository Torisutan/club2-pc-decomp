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

