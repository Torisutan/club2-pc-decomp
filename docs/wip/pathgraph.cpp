// Not exact: aiPathGraph::AdvanceCurrentIsect of src/mcai/pathgraph.cpp. Retail keeps the current point and its number of ways in the
// other two registers (edi and dx) and tests that copy again before the loop.
#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "core/output.h"
#include "data/random.h"

static float PathProbability = -1.0f;

// Round 9: without the local point 88 lines, with point in the loop test 106, as it is 58.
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

// 8 variants: only the order of base and index in the addresses of Points[from].Edges[edge] differs ([ecx + eax + 0x16], retail [eax + ecx + 0x16]).
// Another 9 (inline getters for point and edge, references, from as int): no change.
// 0x004AD350
bool aiPathGraph::Load(datBaseTokenizer &tokenizer, mcRaceBase *race)
{
	bool redoStartCutOnLap = false;
	if (tokenizer.CheckIToken("RedoStartCutOnLap"))
		redoStartCutOnLap = tokenizer.GetInt() > 0;
	int numLaps = 1;
	if (tokenizer.CheckIToken("NumOfLaps"))
		numLaps = tokenizer.GetInt();

	Race = race;
	Shutdown();
	NumPoints = tokenizer.MatchInt("numWaypoints");
	if (MaxPoints == 0)
		Init(NumPoints);
	Clear();
	NumLaps = numLaps;
	RedoStartCutOnLap = redoStartCutOnLap;

	for (int i = 0; i < NumPoints; i++) {
		tokenizer.MatchIToken("waypoint");
		Points[i].Road = tokenizer.GetInt();
		unsigned short unknown02 = tokenizer.GetInt();
		Points[i].Unknown02 = unknown02 > 0;
		float speed = tokenizer.GetFloat();
		Points[i].Speed = speed < 0.01f ? -1.0f : speed * MPH;
		Points[i].Unknown08 = tokenizer.GetFloat();
	}

	int numEdges = tokenizer.MatchInt("numEdges");
	for (int j = 0; j < numEdges; j++) {
		tokenizer.MatchIToken("edge");
		int value = tokenizer.GetInt();
		unsigned short from = value < 0 ? GetStartIndex() : value;
		value = tokenizer.GetInt();
		unsigned short to = value < 0 ? GetEndIndex() : value;
		float probability = tokenizer.GetFloat();
		int shortcut = tokenizer.GetInt();
		bool added = false;
		for (int edge = 0; edge < aiPathPoint::MaxEdges && !added; edge++) {
			if (Points[from].Edges[edge].Point == 0xffff) {
				Points[from].NumEdges++;
				Points[from].Edges[edge].Point = to;
				Points[from].Edges[edge].Probability = probability;
				if (shortcut != -1)
					Points[from].Edges[edge].Shortcut = shortcut;
				else
					Points[from].Edges[edge].Shortcut = 0xffff;
				added = true;
			}
		}
	}

	if (NumLaps > 1) {
		// From the last point to the first one of the next lap, with the shortcuts of the end and of the start.
		aiPathPoint *start = &Points[GetStartIndex()];
		aiPathPoint *first;
		aiPathPoint *last = 0;
		bool hasStartCut;
		bool hasEndCut = false;
		if (start->NumEdges == 0) {
			first = &Points[0];
			hasStartCut = false;
		} else {
			first = &Points[start->Edges[0].Point];
			hasStartCut = true;
		}
		for (int i = 0; i < NumPoints; i++) {
			if (Points[i].NumEdges == 0 || (Points[i].NumEdges == 1 && Points[i].Edges[0].Point == GetEndIndex()))
				last = &Points[i];
		}
		int firstRoad = first->Road;
		int lastRoad = last->Road;
		if (last->NumEdges == 1 && last->Edges[0].Point == GetEndIndex())
			hasEndCut = true;
		if (hasStartCut) {
			if (RedoStartCutOnLap) {
				if (hasEndCut)
					LapShortcut = Race->AddShortcut(last->Edges[0].Shortcut, start->Edges[0].Shortcut, lastRoad, firstRoad);
				else
					LapShortcut = Race->AddShortcut(start->Edges[0].Shortcut, -1, lastRoad, firstRoad);
			} else if (hasEndCut) {
				LapShortcut = Race->AddShortcut(last->Edges[0].Shortcut, -1, lastRoad, firstRoad);
			}
		} else if (hasEndCut) {
			LapShortcut = Race->AddShortcut(last->Edges[0].Shortcut, -1, lastRoad, firstRoad);
		}
	}
	return true;
}
