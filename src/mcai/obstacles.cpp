// How an opponent drives around what is in its way. The file name and all names are ours.
#include "mcai/opponent.h"

#include "data/qsort.h"
#include "mcai/ambientvehicle.h"
#include "mcai/brain.h"
#include "mcai/distance.h"
#include "mcgame/car.h"
#include "vector/geometry.h"
#include <string.h>

enum { MaxInWay = 10 };

static float LookAheadTime = 2.0f;                       // 0x00662924

static Vector3 SortPosition;                             // 0x006990F4

// 0x004BFA30
int aiOpponent::FindPathPoint(const Vector3 &position)
{
	float best = FLT_MAX;
	int index = 0;
	for (int i = 0; i < NumPathPoints; i++) {
		float distance = Dist2(position, Path[i]);
		if (distance < best) {
			best = distance;
			index = i;
		}
	}
	return index;
}

// 0x004BFE80
static int CompareDistance(const void *a, const void *b)
{
	aiObstacle *obstacleA = *(aiObstacle **)a;
	aiObstacle *obstacleB = *(aiObstacle **)b;
	float distanceA = Dist2(SortPosition, obstacleA->GetObstacleMatrix().d);
	float distanceB = Dist2(SortPosition, obstacleB->GetObstacleMatrix().d);
	return distanceA < distanceB ? -1 : 1;
}

// 0x004BFF30
bool aiOpponent::SplitTruck(aiObstacle *obstacle, const Vector3 &direction, float time)
{
	if (obstacle->Virtual14() != aiAmbientVehicle::OBSTACLE_TYPE)
		return false;
	aiAmbientVehicle *vehicle = (aiAmbientVehicle *)obstacle;
	if (!vehicle->Trailer)
		return false;
	const Vector3 &backward = obstacle->GetObstacleMatrix().c;
	if (fabsf(backward.x * direction.x + backward.z * direction.z) > 0.4f)
		return false;

	Vector3 trailerCenter;
	Vector3 truckCenter(0.0f, 0.0f, -2.3f);
	vehicle->Matrix.Transform(truckCenter);
	trailerCenter.Average(vehicle->Type->WheelPositions[9], vehicle->Type->WheelPositions[8]);
	trailerCenter.z += 0.1f;
	vehicle->Trailer->Inst.Matrix.Transform(trailerCenter);

	Vector2 size;
	obstacle->GetSize(size);
	size.y = 3.95f;
	Truck.Size.Set(size);
	Truck.SetMatrix(obstacle->GetObstacleMatrix());
	Truck.Matrix.d.Set(truckCenter);
	Truck.Velocity.Set(obstacle->GetVelocity());

	Vector2 trailerSize;
	obstacle->GetSize(trailerSize);
	trailerSize.y = 2.6f;
	Trailer.Size.Set(trailerSize);
	Trailer.SetMatrix(obstacle->GetObstacleMatrix());
	Trailer.Matrix.d.Set(trailerCenter);
	Trailer.Velocity.Set(obstacle->GetVelocity());
	return true;
}

// The first obstacle between two places.
// 0x004C0110
aiObstacle *aiOpponent::FindObstacle(const Vector3 &from, const Vector3 &to, float margin, int except)
{
	Vector3 direction = to;
	direction.Subtract(from);
	float distance = sqrtf(direction.x * direction.x + direction.z * direction.z + direction.y * direction.y);
	if (distance < 1e-6f)
		return 0;
	direction.InvScale(distance);
	for (int i = 0; i < InWay.Count; i++) {
		if (i != except && InWay.Obstacles[i]->IsInTheWay(from, direction, distance, Velocity, margin, 0))
			return InWay.Obstacles[i];
	}
	return 0;
}

// 0x004C0630
void aiOpponent::FindObstacles()
{
	InWay.Count = 0;
	Nearby.Count = 0;
	const Matrix34 &matrix = Car->Sim->Collider->GetMatrix();
	aiObstacle *target = Brain->GetTarget();
	Vector3 front = matrix.d;
	front.Subtract(matrix.c * HalfLength);
	Vector3 goal = Brain->Goal.Position;
	Vector3 direction = PathDirections[0];
	direction.Scale((Speed + 1.0f) * LookAheadTime);
	float distance = direction.Mag();
	if (distance < 1.0f)
		return;
	direction.InvScale(distance);
	if (distance < 20.0f)
		distance = 20.0f;

	aiObstacle *lists[9];
	RAILNETWORK->Obstacles->GetNeighborsAhead(Cell, Direction, lists);
	int i;
	for (i = 0; i < 9; i++) {
		for (aiObstacle *obstacle = lists[i]; obstacle; obstacle = obstacle->Next) {
			float time;
			if (obstacle != this && obstacle != target
				&& obstacle->IsInTheWay(front, direction, distance, Velocity, 10.0f, &time)) {
				Nearby.Obstacles[Nearby.Count] = obstacle;
				Nearby.Count++;
				if (Nearby.Count >= aiObstacleList::MaxObstacles)
					break;
			}
		}
		if (Nearby.Count >= aiObstacleList::MaxObstacles)
			break;
	}
	if (Nearby.Count > 1) {
		SortPosition = matrix.d;
		ageQsort(Nearby.Obstacles, Nearby.Count, sizeof(aiObstacle *), CompareDistance);
		if (Nearby.Count > MaxInWay)
			Nearby.Count = MaxInWay;
	}

	HasTrailer = false;
	for (i = 0; i < Nearby.Count; i++) {
		if (InWay.Count >= MaxInWay - 1)
			break;
		const Matrix34 &other = Nearby.Obstacles[i]->GetObstacleMatrix();
		if (Dist2(goal, other.d) < 16.0f)
			continue;
		Vector3 relative = Velocity;
		relative.Subtract(Nearby.Obstacles[i]->GetVelocity());
		if (relative.Dot(Velocity) < -0.1f)
			continue;
		Vector3 offset = front - other.d;
		if (relative.Mag() * LookAheadTime < offset.Mag())
			continue;
		if (!Nearby.Obstacles[i]->IsInTheWay(front, direction, distance, Velocity, HalfWidth + ObstructionMargin, &Nearby.Times[i]))
			continue;
		if (Brain->Line.IsValid()) {
			// Not if it is beside the way when the car gets there.
			Vector3 position = Nearby.Obstacles[i]->GetObstacleMatrix().d;
			position.AddScaled(Nearby.Obstacles[i]->GetVelocity(), Nearby.Times[i]);
			float side = GetPathDistance(position);
			Vector2 size;
			float radius = Nearby.Obstacles[i]->GetSize(size) + 1.0f;
			side = fabsf(side);
			if (radius < side)
				continue;
		}
		if (!HasTrailer && SplitTruck(Nearby.Obstacles[i], direction, Nearby.Times[i])) {
			HasTrailer = true;
			InWay.Obstacles[InWay.Count] = &Truck;
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
			InWay.Obstacles[InWay.Count] = &Trailer;
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
		} else {
			InWay.Obstacles[InWay.Count] = Nearby.Obstacles[i];
			InWay.Times[InWay.Count] = Nearby.Times[i];
			InWay.Count++;
		}
	}
}
