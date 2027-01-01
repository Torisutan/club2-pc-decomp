// Functions of src/mcai/obstacles.cpp. All three are EXACT when they stand in that file at their places by address (checked), but they are not
// in src: AvoidObstacles sets FirstPoint twice with the same value. The exe has both stores (0x004C10E2 to 0x004C1109), and without the
// second assignment the function is not exact, but it is a statement without effect. What the original wrote there is not known.
// IsBesideLeft and IsBesideRight are static and only AvoidObstacles calls them.
#include "mcai/opponent.h"

// 0x004BFBE0
static bool IsBesideLeft(const Vector3 &position, const Vector3 &corner, const Vector3 &point)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	return toPoint.CrossY(corner - position) < 0.1f || toPoint.DotProduct(corner - position) < 0.0f;
}

// 0x004BFCC0
static bool IsBesideRight(const Vector3 &position, const Vector3 &corner, const Vector3 &point)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	return toPoint.CrossY(corner - position) > -0.1f || toPoint.DotProduct(corner - position) < 0.0f;
}

// 0x004C0B60
void aiOpponent::AvoidObstacles()
{
	if (InWay.Count == 0)
		return;
	Vector3 position = Car->Sim->Collider->GetMatrix().d;
	Vector3 ahead = Direction;
	BestCost = FLT_MAX;
	Depth = 0;
	Vector3 direction = PathDirections[0];
	int i;
	for (i = 0; i < InWay.Count; i++) {
		int point = FindPathPoint(InWay.Obstacles[i]->GetObstacleMatrix().d);
		Vector3 pathDirection = PathDirections[point];
		InWay.Obstacles[i]->GetCorners(InWay.Times[i], pathDirection, HalfWidth + PassingMargin,
			NearLeft[i], FarLeft[i], NearRight[i], FarRight[i]);
		if (IsBesideLeft(position, NearLeft[i], FarLeft[i])) {
			if (Dist2(position, FarLeft[i]) < 3.0f)
				FarLeft[i] = position + Direction * 3.0f;
			NearLeft[i] = FarLeft[i];
		}
		if (IsBesideRight(position, NearRight[i], FarRight[i])) {
			if (Dist2(position, FarRight[i]) < 3.0f)
				FarRight[i] = position + Direction * 3.0f;
			NearRight[i] = FarRight[i];
		}
	}

	memset(Ways, 0, sizeof(Ways));
	static Vector3 leftNear;                             // 0x00699334
	static Vector3 leftFar;                              // 0x00699328
	static Vector3 rightNear;                            // 0x0069931C
	static Vector3 rightFar;                             // 0x00699310
	for (i = 0; i < InWay.Count; i++) {
		leftNear = NearLeft[i];
		leftFar = FarLeft[i];
		rightNear = NearRight[i];
		rightFar = FarRight[i];
		for (int side = 0; side <= 1; side++) {
			Vector3 nearCorner = side ? rightNear : leftNear;
			Vector3 farCorner = side ? rightFar : leftFar;
			float cost = 0.0f;
			if (Brain->Line.IsValid()) {
				float distance = Brain->GetLineDistance(nearCorner);
				if (distance < 2.0f)
					cost = (2.0f - distance) * 0.5f;
			}
			if (Brain->Line.IsValid())
				GetPathDistance(nearCorner);
			if (direction.FlatDot(nearCorner - position) > 0.0f && Dist2(position, farCorner) > 9.0f) {
				int point = FindPathPoint(nearCorner);
				const Vector3 &pathPoint = Path[point];
				const Vector3 &pathDirection = PathDirections[point];
				float cross = pathDirection.CrossY(nearCorner - pathPoint);
				if (side > 0)
					cross *= -1.0f;
				if (cross < 0.0f && !FindObstacle(position, pathPoint, HalfWidth + ObstructionMargin, i)) {
					nearCorner = farCorner = pathPoint;
				} else if (FindObstacle(position, nearCorner, HalfWidth + ObstructionMargin, i))
					continue;
				FirstPoint = nearCorner;
				FirstPoint.Set(nearCorner);              // a second time, as in the exe
				FindWay(position, ahead, i, nearCorner, farCorner, side == 0, cost);
			}
		}
	}

	if (BestCost != FLT_MAX) {
		Goal.Position.Set(BestPoint);
		Goal.Direction.Set(PathDirections[FindPathPoint(Goal.Position)]);
	}
}
