// The file name is ours. For the names see the header.
#include "mcped/pedmover.h"

#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/railnetwork.h"
#include "mcgame/racepeds.h"
#include "mcped/ped.h"
#include "ph/boundotgrid.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/polygon.h"
#include "vector/mathutil.h"

static Vector3 ProbeUp(0.0f, 1.0f, 0.0f);                // 0x006736D4

// 0x00543410
mcPedMover::mcPedMover()
{
	Ped = 0;
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Backward = false;
	Flat = false;
	Rail = 0;
	NextRail = 0;
	StartNode = 0;
	EndNode = 0;
	Length = 1.0f;
	CurveStart.Zero();
	CurveTangent.Zero();
	CurveA.Zero();
	CurveB.Zero();
	Part = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	InvSpeed = 1.0f;
	Speed = 0.0f;
}

// 0x005434A0
void mcPedMover::SetControlled(mcControlledPed *controlled)
{
	Path.Init(controlled);
}

// 0x005434B0
void mcPedMover::ForgetGround()
{
	Ground = 0;
	GroundVertices = 0;
}

// 0x005434C0
void mcPedMover::Remove()
{
	if (Rail) {
		if (Rail->Occupied.Add(-5.0f) < 0.0f)
			Rail->Occupied.Set(0.0f);
	}
	Rail = NextRail = 0;
	ForgetGround();
}

// 0x00543510
void mcPedMover::UpdateWaiting()
{
	if (Rail && !(RAILNETWORK->GetNode(Rail->StartNode)->Flags & aiRailNode::FLAG_WAIT))
		Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
}

// 0x00543540
void mcPedMover::UpdateScared()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x00543680
void mcPedMover::RemoveControlled()
{
	ForgetGround();
}

// 0x00543690
int mcPedMover::UpdateIdle()
{
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	if (IdleTime >= 0.0f) {
		IdleTime -= datTimeManager::GetSeconds();
		if (IdleTime <= 0.0f) {
			IdleTime = 0.0f;
			return 1;
		}
		return 0;
	}
	return -1;
}

// 0x00543960
void mcPedMover::InitCurve()
{
	const aiRailNode *start = RAILNETWORK->GetNode(StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(EndNode);
	Length = Rail->Length * 0.1f;
	CurveStart = start->Position;
	CurveTangent = start->Direction;
	CurveTangent.Scale(Length);
	Vector3 from;
	Vector3 to;
	from.Scale(start->Direction, Length);
	to.Scale(end->Direction, Length);
	if (Backward) {
		CurveTangent.Negate();
		from.Negate();
		to.Negate();
	}
	CurveA.x = start->Position.x * 2.0f - end->Position.x * 2.0f + from.x + to.x;
	CurveA.y = start->Position.y * 2.0f - end->Position.y * 2.0f + from.y + to.y;
	CurveA.z = start->Position.z * 2.0f - end->Position.z * 2.0f + from.z + to.z;
	CurveB.x = end->Position.x * 3.0f - start->Position.x * 3.0f - from.x * 2.0f - to.x;
	CurveB.y = end->Position.y * 3.0f - start->Position.y * 3.0f - from.y * 2.0f - to.y;
	CurveB.z = end->Position.z * 3.0f - start->Position.z * 3.0f - from.z * 2.0f - to.z;
	Flat = fabsf(start->Position.y - end->Position.y) < 0.1f;
}

// 0x00543B50
void mcPedMover::Evaluate(float t, Vector3 &position, Vector3 &direction)
{
	position.x = ((CurveA.x * t + CurveB.x) * t + CurveTangent.x) * t + CurveStart.x;
	position.y = ((CurveA.y * t + CurveB.y) * t + CurveTangent.y) * t + CurveStart.y;
	position.z = ((CurveA.z * t + CurveB.z) * t + CurveTangent.z) * t + CurveStart.z;
	direction.x = (CurveA.x * t + CurveB.x * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.x;
	direction.y = 0.0f;
	direction.z = (CurveA.z * t + CurveB.z * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.z;
}

// 0x00543C00
void mcPedMover::EvaluateFlat(float t, Vector3 &position, Vector3 &direction)
{
	position.x = ((CurveA.x * t + CurveB.x) * t + CurveTangent.x) * t + CurveStart.x;
	position.z = ((CurveA.z * t + CurveB.z) * t + CurveTangent.z) * t + CurveStart.z;
	direction.x = (CurveA.x * t + CurveB.x * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.x;
	direction.z = (CurveA.z * t + CurveB.z * (2.0f / 3.0f)) * t * 3.0f + CurveTangent.z;
}

// 0x00543C90
void mcPedMover::InitCurve(const Vector3 &from, const Vector3 &fromDirection, const Vector3 &to, const Vector3 &toDirection)
{
	CurveStart = from;
	CurveTangent = fromDirection;
	Length = CurveStart.Dist(to);
	CurveTangent.Scale(Length * 0.5f);
	Vector3 toTangent;
	toTangent.Set(toDirection);
	toTangent.Scale(Length);
	CurveA.x = CurveStart.x * 2.0f - to.x * 2.0f + CurveTangent.x + toTangent.x;
	CurveA.y = CurveStart.y * 2.0f - to.y * 2.0f + toTangent.y;	// without CurveTangent.y, as in B
	CurveA.z = CurveStart.z * 2.0f - to.z * 2.0f + CurveTangent.z + toTangent.z;
	CurveB.x = to.x * 3.0f - CurveStart.x * 3.0f - CurveTangent.x * 2.0f - toTangent.x;
	CurveB.y = to.y * 3.0f - CurveStart.y * 3.0f - toTangent.y;
	CurveB.z = to.z * 3.0f - CurveStart.z * 3.0f - CurveTangent.z * 2.0f - toTangent.z;
	Flat = fabsf(from.y - to.y) < 0.01f;
}

// 0x00543E10
void mcPedMover::UpdateMatrix()
{
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x005440A0
void mcPedMover::TurnAround()
{
	Part = 1.0f - Part;
	unsigned short node = StartNode;
	StartNode = EndNode;
	EndNode = node;
	Backward = !Backward;
	NextRail = ChooseNextRail(Rail);
	InitCurve();
	Offset = -Offset;
	Evaluate(Part, Position, Direction);
	InvSpeed = Direction.InvMag();
	Direction.Scale(InvSpeed);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	UpdateMatrix();
}

// 0x00544190
bool mcPedMover::FindGround(Vector3 &position)
{
	if (Part < 0.05f)
		ForgetGround();
	phSegment segment;
	phIntersection intersection;
	intersection.Position.y = 0.0f;
	segment.Set(position + ProbeUp, position - ProbeUp);
	if (Ground && !Ground->TestSegmentDirected(GroundVertices, segment, &intersection, 2.0f)) {
		Ground = 0;
		GroundVertices = 0;
	}
	if (!Ground) {
		if (!PHLEVEL->TestSegment(&segment, &intersection, &Ped->Inst, 0x11)) {
			segment.StartPos.y += 3.0f;
			segment.EndPos.y -= 5.0f;
			if (!PHLEVEL->TestSegment(&segment, &intersection, &Ped->Inst, 0x11))
				return false;
		}
		phBound *bound = intersection.Inst->Archetype->Bound;
		if (bound) {
			int type = bound->GetType();
			if (type == phBoundOTGrid::GRID) {
				phBoundPolygonal *octree = ((phBoundOTGrid *)bound)->GetOctree(intersection.Part);
				Ground = &octree->Polygons[intersection.Index];
				GroundVertices = octree->Vertices;
			} else if (type == phBound::GEOMETRY || type == phBound::OCTREE || type == phBound::QUADTREE) {
				phBoundPolygonal *polygonal = (phBoundPolygonal *)bound;
				Ground = &polygonal->Polygons[intersection.Index];
				GroundVertices = polygonal->Vertices;
			}
		}
	}
	position.y = intersection.Position.y;
	return true;
}

// 0x00544360
bool mcPedMover::Start(unsigned short rail, float part)
{
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	Backward = irand() & 0x40 ? true : false;
	Rail = RAILNETWORK->GetRail(rail);
	NextRail = ChooseNextRail(Rail);
	if (!NextRail) {
		Rail = 0;
		return false;
	}
	Rail->Occupied.Add(5.0f);
	InitCurve();
	Part = part;
	Evaluate(part, Position, Direction);
	InvSpeed = Direction.InvMag();
	Direction.Scale(InvSpeed);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	UpdateMatrix();
	ForgetGround();
	return true;
}

// 0x00544870
void mcPedMover::UpdateJumping()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float distance = datTimeManager::GetSeconds() * Speed;
	Vector3 direction;
	direction.Set(matrix.a);
	direction.Normalize();
	direction.Scale(distance);
	Position.Add(direction);
	Position.Add(Side);
	Offset = 0.0f;
	Side.Zero();
	FindGround(Position);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// 0x005451A0
void mcPedMover::StartReturn(const Vector3 &position, const Vector3 &direction)
{
	InitCurve(Position, Direction, position, direction);
	Part = 0.0f;
	ForgetGround();
}

// 0x005451D0
void mcPedMover::SkipStart()
{
	int state = Path.GetNodeState();
	ForgetGround();
	while (state != mcPedBrain::STATE_START) {
		IdleTime = Path.GetNodeTime();
		state = Path.GetNodeState();
		if (state == mcPedBrain::STATE_CONTROLLED)
			IdleTime = 0.0f;
		else if (IdleTime < 0.0f)
			state = mcPedBrain::STATE_CONTROLLED;
		Ped->Brain.NextState = state;
		Path.Advance();
	}
	InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
	Part = 1.0f;
	Evaluate(1.0f, Position, Direction);
	FindGround(Position);
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	float offset = Clamp(Offset, -1.0f, 1.0f);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(offset);
	Matrix34 matrix;
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}
