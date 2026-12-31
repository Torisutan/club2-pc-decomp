#include "mcai/pathgraph.h"
#include "mcai/railnetwork.h"
#include "mcgame/racemgr.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/tokenizer.h"
#include "vector/mathutil.h"

#include <float.h>

void operator delete[](void *block);

// With the option pathProb every choice of a way is this one. Our name.
static float PathProbability = -1.0f;

// 0x004ACD00
aiPathEdge::aiPathEdge()
{
	Probability = -1.0f;
	Shortcut = 0xffff;
	Point = 0xffff;
}

// 0x004AD220
aiPathPoint::aiPathPoint()
{
	Unknown08 = Speed = -1.0f;
	Road = NoRoad;
	Unknown02 = false;
	NumEdges = 0xffff;
}

// 0x004ACD20
void aiPathPoint::Copy(const aiPathPoint &point)
{
	Unknown02 = point.Unknown02;
	Road = point.Road;
	Speed = point.Speed;
	Unknown08 = point.Unknown08;
	NumEdges = point.NumEdges;
	for (int i = 0; i < NumEdges; i++) {
		Edges[i].Probability = point.Edges[i].Probability;
		Edges[i].Shortcut = point.Edges[i].Shortcut;
		Edges[i].Point = point.Edges[i].Point;
	}
}

// 0x004ACD80
void aiPathGraph::Clear()
{
	if (MaxPoints > 0) {
		for (int i = 0; i < NumPoints + 2; i++) {
			Points[i].NumEdges = 0;
			Points[i].Road = aiPathPoint::NoRoad;
		}
	}
}

// 0x004ACDD0
void aiPathGraph::Clear(int numPoints)
{
	if (MaxPoints > 0) {
		for (int i = 0; i < numPoints + 2; i++) {
			Points[i].NumEdges = 0;
			Points[i].Road = aiPathPoint::NoRoad;
		}
	}
}

// 0x004ACE10
void aiPathGraph::ClearPassed()
{
	for (int i = 0; i < 10; i++)
		Passed[i] = -1;
}

// 0x004ACE30
void aiPathGraph::AddPassed(const aiPathPoint *point)
{
	if (point) {
		int index = point - Points;
		for (int i = 9; i > 0; i--)
			Passed[i] = Passed[i - 1];
		Passed[0] = index;
	}
}

// 0x004ACE80
void aiPathGraph::RewindToPoint(const Vector3 &position)
{
	Vector2 position2;
	position2.x = position.x;
	position2.y = position.z;
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	for (int i = 0; i < 10; i++) {
		if (Passed[i] >= 0) {
			aiRoad *isect = RAILNETWORK->GetRoad(Points[Passed[i]].Road);
			float distance = position2.Dist2(isect->Center);
			if (distance < nearestDistance) {
				nearest = Passed[i];
				nearestDistance = distance;
			}
		}
	}
	if (nearest >= 0)
		Current = &Points[nearest];
	else
		Errorf("aiPathGraph:RewindToPoint - no passed points found");
}

// 0x004ACF50
bool aiPathGraph::IsAtEnd() const
{
	if (Current && (Current->NumEdges || LapsLeft))
		return false;
	return true;
}

// 0x004ACF70
aiPathPoint *aiPathGraph::GetCurrent() const
{
	return Current && Current->Road != aiPathPoint::NoRoad ? Current : 0;
}

// 0x004ACF90
bool aiPathGraph::GetCurrentUnknown02() const
{
	aiPathPoint *point = GetCurrent();
	return point ? point->Unknown02 : false;
}

// 0x004ACFA0
float aiPathGraph::GetCurrentSpeed() const
{
	aiPathPoint *point = GetCurrent();
	return point ? point->Speed : 250.0f * MPH;
}

// 0x004ACFC0
aiRoad *aiPathGraph::GetCurrentIsect() const
{
	aiPathPoint *point = GetCurrent();
	return point ? RAILNETWORK->GetRoad(point->Road) : 0;
}

// 0x004ACFE0
aiRoad *aiPathGraph::GetNextIsect() const
{
	aiPathEdge &edge = Current->Edges[0];
	return RAILNETWORK->GetRoad(Points[edge.Point].Road);
}

// 0x004AD1F0
void aiPathGraph::SetPoint(int index, const aiPathPoint &point)
{
	Points[index].Copy(point);
	NumPoints = index + 1;
}

// 0x004AD260
void aiPathGraph::Init(int numPoints)
{
	if (numPoints > 0) {
		MaxPoints = numPoints + 2;
#line 91 "pathgraph.cpp"
		Points = NEW aiPathPoint[MaxPoints];
	} else {
		MaxPoints = 0;
		Points = 0;
	}
	NumPoints = numPoints;
	LapsLeft = 0;
	NumLaps = 1;
	RedoStartCutOnLap = false;
}

// 0x004AD2E0
void aiPathGraph::Reset()
{
	if (NumPoints)
		Current = &Points[Points[NumPoints].NumEdges ? NumPoints : 0];
	else
		Current = 0;
	LapsLeft = NumLaps - 1;
	ClearPassed();
}

// 0x004AD340
void aiPathGraph::Shutdown()
{
	NumPoints = 0;
	Current = 0;
	ClearPassed();
}

// 0x004AD780
aiPathGraph::aiPathGraph(int numPoints)
{
	MaxPoints = 0;
	Race = 0;
	Current = 0;
	LapShortcut = -1;
	datArgParser::Get("pathProb", 0, PathProbability);
	Init(numPoints);
	Shutdown();
}

// 0x004AD7C0
aiPathGraph::~aiPathGraph()
{
	delete[] Points;
}
