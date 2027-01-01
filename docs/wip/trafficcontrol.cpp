// The rest of src/mcai/trafficcontrol.cpp.
#include "mcai/trafficcontrol.h"
#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "mcai/railnetwork.h"
#include "mcai/trafficlight.h"
#include "vector/geometry.h"

// Not exact: esi and edi are the other way round, all else is the same. 9 versions tried.
// 0x00501FB0
void aiTrafficControl::CalculateIsectRoadIndex()
{
	float z = 0.0f;
	float x = 0.0f;
	for (short i = 0; i < Count; i++) {
		x += RAILNETWORK->GetTrafficLight(Indices[i])->Matrix.d.x;
		z += RAILNETWORK->GetTrafficLight(Indices[i])->Matrix.d.z;
	}
	float scale = 1.0f / Count;
	x *= scale;
	z *= scale;
	int road = RAILNETWORK->FindNearestRoad(Vector3(x, 0.0f, z));
	if (road == -1)
		Errorf("aiTrafficControl::CalculateIsectRoadIndex() could not find a road for the TLC< Road %d, Avg Center (%f , %f)", Intersection, x, z);
	Intersection = road;
}

// Not exact: the counter of the outer loop gets ebx instead of a register of its own. 8 versions tried.
// Round 9: With rail as a local 2 lines: retail loads it after the test of countB. 7 variants.
// 0x00502670
bool aiTrafficControl::CheckPair(short pair)
{
	short first = (pair - 1) * 2;
	if (first == Count - 1)
		return true;
	const aiRail *railsA[MaxRails];
	const aiRail *railsB[MaxRails];
	const aiTrafficLight *light = RAILNETWORK->GetTrafficLight(CrossLights[first]);
	int countA = 0;
	FindRails(light, railsA, countA);
	light = RAILNETWORK->GetTrafficLight(CrossLights[first + 1]);
	int countB = 0;
	FindRails(light, railsB, countB);
	for (int i = 0; i < countA; i++) {
		const aiRail *rail = railsA[i];
		for (int j = 0; j < countB; j++) {
			if (DoRailsCross(rail, railsB[j]))
				return false;
		}
	}
	return true;
}

// Not exact: retail keeps 0 in edi from the start on, and 0x10 in bl in the last loop. 9 versions tried.
// 0x005027B0
void aiTrafficControl::Init()
{
	Current = 0;
	Timer = -1000.0f;
	IsYellow = true;
	GreenPeriod = 10.0f;
	ForceGreenTimer = -1.0f;
	CrossTraffic = 0;
	ForcedGreenLight = 0xffff;
	for (int i = 0; i < MaxCrossTraffic; i++)
		CrossLights[i] = -1;
	FindPairs();
	CheckPairs();
	if (Intersection == 0xffff)
		CalculateIsectRoadIndex();
	for (short j = 0; j < Count; j++)
		RAILNETWORK->GetTrafficLight(Indices[j])->Reset();
	Synchronize();
	for (short k = 0; k < Count; k++) {
		if (RAILNETWORK->GetTrafficLight(Indices[k])->State & aiTrafficLight::FLAG_STOP_SIGN)
			GreenPeriod = 1.75f;
	}
}
