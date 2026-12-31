// Not exact: aiPathGraph::AdvanceCurrentIsect of src/mcai/pathgraph.cpp. Retail keeps the current point and its number of ways in the
// other two registers (edi and dx) and tests that copy again before the loop.
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "core/output.h"
#include "data/random.h"

static float PathProbability = -1.0f;

// 0x004AD010
aiRoad *aiPathGraph::AdvanceCurrentIsect(int &shortcut)
{
	shortcut = 0xffff;
	if (!Current) {
		Errorf("aiPathGraph - AdvanceCurrentIsect called, but there is no current path point");
		return 0;
	}

	float choice = Random.frand();
	if (PathProbability >= 0.0f)
		choice = PathProbability;
	if (Current == &Points[NumPoints - 1])
		Displayf("lastIsect");
	AddPassed(GetCurrent());

	aiPathPoint *point = Current;
	bool toEnd = point->NumEdges == 1 && point->Edges[0].Point == GetEndIndex();
	bool moreLaps = LapsLeft > 0;
	if (point->NumEdges && !(toEnd && moreLaps)) {
		for (int i = 0; i < Current->NumEdges; i++) {
			choice -= point->Edges[i].Probability;
			if (choice <= 0.0f) {
				Current = &Points[point->Edges[i].Point];
				shortcut = point->Edges[i].Shortcut;
				return GetCurrentIsect();
			}
		}
		Quitf("aiPathGraph::AdvanceCurrentIsect - path choices don't add to 1");
		Displayf("aiPathGraph:AdvanceCurrentIsect - reached end of graph");
		return 0;
	}
	if (moreLaps) {
		Displayf("aiPathGraph:AdvanceCurrentIsect - completed lap, remaining %d", LapsLeft);
		if (Points[GetStartIndex()].NumEdges == 1)
			Current = &Points[Points[GetStartIndex()].Edges[0].Point];
		else
			Current = Points;
		if (LapShortcut >= 0)
			shortcut = LapShortcut;
		LapsLeft--;
		return GetCurrentIsect();
	}
	Current = 0;
	return GetCurrentIsect();
}
