// The functions of src/mcped/pedmover.cpp that do not match yet.
#include "mcped/pedmover.h"

#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "mcai/railnetwork.h"
#include "mcgame/racepeds.h"
#include "mcped/ped.h"
#include "ph/level.h"
#include "vector/mathutil.h"

// How far it may walk beside the middle, and how near things may count.
static const float WideRadius = 0.75f;                   // 0x0064EC4C
static const float MaxRadius = 1.0f;                     // 0x0064EC50
static const float MaxOffset = 2.0f;                     // 0x0064EC54

// Two instructions stand elsewhere: before the first loop the exe loads RAILNETWORK->Rails after EndNode, Backward and road->Rails, we do before.
// The form with GetRail in both branches is what gives the registers of the second loop. 11 variants.
// 0x00543790
aiRail *mcPedMover::ChooseNextRail(aiRail *rail)
{
	if (!Backward) {
		StartNode = rail->StartNode;
		EndNode = rail->EndNode;
	} else {
		StartNode = rail->EndNode;
		EndNode = rail->StartNode;
	}
	aiRail *rails[16];
	unsigned short count = 0;
	const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
	for (int i = 0; i < road->NumRails; i++) {
		unsigned short node;
		aiRail *next;
		if (!Backward) {
			next = RAILNETWORK->GetRail(road->Rails[i]);
			node = next->StartNode;
		} else {
			next = RAILNETWORK->GetRail(road->Rails[i]);
			node = next->EndNode;
		}
		if (node == EndNode && (next->Flags & aiRail::FLAG_SIDEWALK))
			rails[count++] = next;
	}
	for (int i = 0; i < road->NumNeighbors; i++) {
		const aiRoad *neighbor = RAILNETWORK->GetRoad(road->Neighbors[i]);
		for (int j = 0; j < neighbor->NumRails; j++) {
			unsigned short node;
		aiRail *next;
		if (!Backward) {
			next = RAILNETWORK->GetRail(neighbor->Rails[j]);
			node = next->StartNode;
		} else {
			next = RAILNETWORK->GetRail(neighbor->Rails[j]);
			node = next->EndNode;
		}
		if (node == EndNode && (next->Flags & aiRail::FLAG_SIDEWALK))
			rails[count++] = next;
		}
	}
	if (count < 1)
		return rail;
	if (count < 2)
		return rails[0];
	return rails[irand() % count];
}

// Only a block stands elsewhere: the exe has the last else block after the first jmp of the first Clamp, we have it at the end. The odd
// comparison with fabsf(0.0f) is right: it is in the exe, and gives these instructions only in this form. 10 variants.
// 0x00543EA0
void mcPedMover::Avoid(float part, float distance, const Matrix34 &matrix)
{
	float push = 0.0f;
	const phInst *inst = Ped->FindNearestInst();
	if (inst) {
		Vector3 offset;
		offset.Subtract(inst->GetPosition(), matrix.d);
		float ahead = offset.Dot(matrix.c);
		float side = offset.Dot(matrix.a);
		if (ahead > 0.0f) {
			float radius = inst->Archetype->Bound->GetRadius() + 0.5f;
			if (inst->Archetype->TypeFlags & 0x2000)
				radius = WideRadius;
			else if (!(inst->Archetype->TypeFlags & 0x800) && radius > MaxRadius)
				radius = MaxRadius;
			if (side > 0.0f)
				side = Min(side - radius, 0.0f);
			else
				side = Max(side + radius, 0.0f);
			push = Max(distance, ahead) / ahead * side;
		}
		if (fabsf(0.0f) > fabsf(push))
			Approach(Offset, Clamp(Offset, 0.0f, MaxOffset), 0.5f, datTimeManager::GetSeconds());
		else
			Approach(Offset, Clamp(push + Offset, 0.0f, MaxOffset), 0.5f, datTimeManager::GetSeconds());
	} else {
		Offset = Lerp(0.02f, Offset, WantedOffset);
	}
}

// 13 instructions differ, all in the expanded InvMag: the exe keeps copies of the squares on the x87 stack as everywhere else, we multiply in
// place. 10 variants.
// 0x00544C90
bool mcPedMover::StartControlled(mcControlledPed *controlled)
{
	Matrix34 matrix;
	WantedOffset = 0.0f;
	Offset = 0.0f;
	Position.Zero();
	Direction.Zero();
	Side.Zero();
	Path.Reset();
	mcPedBrain &brain = Ped->Brain;
	brain.NextState = Path.GetStartState();
	Position = Path.GetPosition();
	Direction = Path.GetDirection();
	IdleTime = Path.GetStartTime();
	InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
	Part = 0.0f;
	FindGround(Position);
	if (controlled->NumVariants > 1)
		Part = Random.frand();
	InvSpeed = Direction.InvMag();
	Direction.Scale(InvSpeed);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	ForgetGround();
	return true;
}

// Four instructions differ: 1.0f / length is computed before Part is loaded, and then multiplied. 10 variants.
// 0x00544EA0
void mcPedMover::UpdateControlled()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float part = Part;
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			IdleTime = Path.GetNodeTime();
			int state = Path.GetNodeState();
			if (state == mcPedBrain::STATE_CONTROLLED)
				IdleTime = 0.0f;
			else if (IdleTime < 0.0f)
				state = mcPedBrain::STATE_CONTROLLED;
			Ped->Brain.NextState = state;
			if (!Path.Advance()) {
				if (state == mcPedBrain::STATE_CONTROLLED) {
					Warningf("mcPedMover::UpdateControlled() -- Last state can't be walking");
					Ped->Brain.NextState = mcPedBrain::STATE_STANDING;
				}
				return;
			}
			float length = Length;
			InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
			if (state == mcPedBrain::STATE_CONTROLLED) {
				Part = 1.0f / length * (Part - 1.0f) * Length;
				if (Part > 1.0f)
					Part = 0.0f;
			} else {
				Part = 0.0f;
			}
		}
		Avoid(part, distance, matrix);
		Evaluate(Part, Position, Direction);
		if (!Flat)
			FindGround(Position);
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	float offset = Clamp(Offset, -1.0f, 1.0f);
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}

// EXACT, but only with Avoid, and with all functions of src/mcped/pedmover.cpp in the order of their addresses (tested; in this file it
// differs): the compiler has to know which registers the functions before it leave alone. Goes back with Avoid.
// 0x005444B0
void mcPedMover::UpdateWalking()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	float part = Part;
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			int wait = RAILNETWORK->GetNode(Rail->EndNode)->Flags & aiRailNode::FLAG_WAIT;
			Part -= 1.0f;
			float invLength = 1.0f / (NextRail->Length * 0.1f);
			Part *= invLength * Length;
			if (Rail->Occupied.Add(-5.0f) < 0.0f)
				Rail->Occupied.Set(0.0f);
			Rail = NextRail;
			Rail->Occupied.Add(5.0f);
			NextRail = ChooseNextRail(Rail);
			if (!NextRail) {
				Ped->Deactivate();
				return;
			}
			if (wait && Rail->Length > 50)
				Ped->Brain.NextState = mcPedBrain::STATE_WAITING;
			else if (Ped->Brain.State != mcPedBrain::STATE_WALKING)
				Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
			InitCurve();
			if (Rail == NextRail)
				Backward = !Backward;
		}
		RAILNETWORK->Obstacles->Remove(Ped);
		if (RAILNETWORK->GetRoad(Rail->Road)->Type == aiRoad::TYPE_INTERSECTION)
			RAILNETWORK->Obstacles->Update(Ped);
		Avoid(part, distance, matrix);
		if (Rail->Flags & aiRail::FLAG_FLAT) {
			EvaluateFlat(Part, Position, Direction);
			Position.y = RAILNETWORK->GetNode(EndNode)->Position.y;
		} else {
			Evaluate(Part, Position, Direction);
			FindGround(Position);
		}
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.a.Normalize();
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
	const aiRailNode *node = RAILNETWORK->GetNode(Rail->StartNode);
	if (node->Flags & aiRailNode::FLAG_WAIT && node->NumRails > 0 && Part > 0.25f && Rail->Length > 50 &&
		Ped->Brain.State != mcPedBrain::STATE_RUNNING)
		Ped->Brain.NextState = mcPedBrain::STATE_RUNNING;
}

// EXACT, but only together with Avoid, as UpdateWalking.
// 0x00544A20
void mcPedMover::UpdateReturning()
{
	Matrix34 matrix;
	matrix.Set(Ped->Model.Matrix);
	if (Speed != 0.0f) {
		float distance = datTimeManager::GetSeconds() * Speed;
		Part += distance * InvSpeed;
		if (Part >= 1.0f) {
			ForgetGround();
			if (Rail && NextRail) {
				InitCurve();
				Part = Ped->Brain.GetSavedPart();
				Ped->Brain.NextState = mcPedBrain::STATE_WALKING;
			} else if (Path.IsRoute()) {
				InitCurve(Position, Direction, Path.GetNodePosition(), Path.GetNodeDirection());
				Part = 0.0f;
				Ped->Brain.NextState = mcPedBrain::STATE_CONTROLLED;
			} else {
				Part = 1.0f;
				Ped->Brain.NextState = mcPedBrain::STATE_STANDING;
			}
			Ped->Brain.Returning = false;
		}
		Avoid(Part, distance, matrix);
		Evaluate(Part, Position, Direction);
		ForgetGround();
		FindGround(Position);
	}
	InvSpeed = Direction.InvMag();
	Direction.Normalize();
	Offset = 0.0f;
	Side.Set(Direction.z, 0.0f, -Direction.x);
	Side.Scale(Offset);
	matrix.a.Set(Direction.z, 0.0f, -Direction.x);
	matrix.b.Set(YAXIS);
	matrix.c.Set(Direction.x, 0.0f, Direction.z);
	matrix.d.Add(Position, Side);
	Ped->Model.SetMatrix(matrix);
}
