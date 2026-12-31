// The functions of src/mcai/obstacles.cpp that do not match yet, for its place in the file by address.
// What is known of the way from one obstacle to another one.
enum {
	WAY_FROM_LEFT = 1, WAY_LEFT_TO_LEFT = 2, WAY_LEFT_TO_RIGHT = 4,
	WAY_FROM_RIGHT = 0x10, WAY_RIGHT_TO_LEFT = 0x20, WAY_RIGHT_TO_RIGHT = 0x40
};

static char Ways[MaxInWay][MaxInWay];                    // 0x00699088
static int Depth;                                        // 0x006990EC
static float BestCost;                                   // 0x006990F0
static Vector3 BestPoint;                                // 0x00699100
static Vector3 NearLeft[MaxInWay];                       // 0x00699120
static Vector3 FarRight[MaxInWay];                       // 0x00699198
static Vector3 FarLeft[MaxInWay];                        // 0x00699210
static Vector3 FirstPoint;                               // 0x00699288
static Vector3 NearRight[MaxInWay];                      // 0x00699298

// EXACT, but static and called only by FindWay: the compiler drops it without that.
// 0x004BF9B0
static bool SafeNormalize(Vector3 &v)
{
	float mag2 = v.Mag2();
	if (mag2 < 0.001f)
		return false;
	v.Scale(mag2 != 0.0f ? 1.0f / sqrtf(mag2) : 0.0f);
	return true;
}

// 10 variants: only the order of the x87 products of CrossY and Dot differs. The nearest one ends with
// return toPoint.CrossY(corner - position) < 0.1f || toPoint.Dot(corner - position) < 0.0f;
// 0x004BFBE0
static bool IsBesideLeft(const Vector3 &position, const Vector3 &point, const Vector3 &corner)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	Vector3 toCorner = corner - position;
	return toPoint.CrossY(toCorner) < 0.1f || toPoint.Dot(toCorner) < 0.0f;
}

// 10 variants: as IsBesideLeft.
// 0x004BFCC0
static bool IsBesideRight(const Vector3 &position, const Vector3 &point, const Vector3 &corner)
{
	if (Dist2(position, corner) < 1.0f)
		return true;
	Vector3 toPoint = point;
	toPoint.Subtract(position);
	toPoint.Normalize();
	Vector3 toCorner = corner - position;
	return toPoint.CrossY(toCorner) > -0.1f || toPoint.Dot(toCorner) < 0.0f;
}

// 10 variants: retail counts the loop with a pointer to Path[i].z, ours with one to PathDirections[i].
// Less than 0 on one side of the way.
// 0x004BFDA0
float aiOpponent::GetPathDistance(const Vector3 &position)
{
	bool positive = false;
	float best = FLT_MAX;
	for (int i = 0; i < NumPathPoints - 1; i++) {
		float distance;
		if (i < NumPathPoints - 2)
			distance = position.FlatDist2(Path[i]);
		else
			distance = FUN_00611450(Path[i], PathDirections[i], position);
		if (distance < best) {
			best = distance;
			Vector3 normal(PathDirections[i].z, 0.0f, -PathDirections[i].x);
			if (normal.x * position.x + normal.z * position.z > normal.x * Path[i].x + normal.z * Path[i].z)
				positive = false;
			else
				positive = true;
		}
	}
	return (positive ? 1.0f : -1.0f) * sqrtf(best);
}

// 12 variants, over the limit by mistake: retail keeps nearCorner out of registers until the loop, so toCorner is subtracted in
// another order and the stack frame is 4 bytes less; the terms of toObstacle.Dot(toCorner) are in another order.
// Goes on from a corner of an obstacle: straight to the goal, or past the next ones. The cost is how much the car has to turn.
// 0x004C0210
void aiOpponent::FindWay(const Vector3 &position, const Vector3 &direction, int obstacle, const Vector3 &nearCorner,
	const Vector3 &farCorner, bool left, float cost)
{
	Vector3 toCorner = nearCorner;
	toCorner.Subtract(position);
	if (toCorner.x * direction.x + toCorner.z * direction.z < 0.0f)
		return;
	toCorner.y = 0.0f;
	if (!SafeNormalize(toCorner))
		toCorner = direction;
	cost += fabsf(toCorner.x * direction.z - toCorner.z * direction.x);
	if (BestCost != FLT_MAX && cost > BestCost)
		return;

	bool blocked = FindObstacle(nearCorner, Brain->Goal.Position, HalfWidth, -1) != 0;
	if (blocked && Depth <= MaxRecursion && obstacle < InWay.Count - 1) {
		Depth++;
		for (int i = obstacle + 1; i < InWay.Count; i++) {
			Vector3 toObstacle;
			toObstacle.Subtract(InWay.Obstacles[i]->GetObstacleMatrix().d, position);
			if (toObstacle.Dot(toCorner) > 0.0f) {
				if (left) {
					if (!(Ways[obstacle][i] & WAY_FROM_LEFT)) {
						if (!FindObstacle(nearCorner, NearLeft[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_LEFT_TO_LEFT;
						if (!FindObstacle(nearCorner, NearRight[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_LEFT_TO_RIGHT;
						Ways[obstacle][i] |= WAY_FROM_LEFT;
					}
					if (Ways[obstacle][i] & WAY_LEFT_TO_LEFT)
						FindWay(nearCorner, toCorner, i, NearLeft[i], FarLeft[i], true, cost);
					if (Ways[obstacle][i] & WAY_LEFT_TO_RIGHT)
						FindWay(nearCorner, toCorner, i, NearRight[i], FarRight[i], false, cost);
				} else {
					if (!(Ways[obstacle][i] & WAY_FROM_RIGHT)) {
						if (!FindObstacle(nearCorner, NearLeft[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_RIGHT_TO_LEFT;
						if (!FindObstacle(nearCorner, NearRight[i], HalfWidth + ObstructionMargin, -1))
							Ways[obstacle][i] |= WAY_RIGHT_TO_RIGHT;
						Ways[obstacle][i] |= WAY_FROM_RIGHT;
					}
					if (Ways[obstacle][i] & WAY_RIGHT_TO_LEFT)
						FindWay(nearCorner, toCorner, i, NearLeft[i], FarLeft[i], true, cost);
					if (Ways[obstacle][i] & WAY_RIGHT_TO_RIGHT)
						FindWay(nearCorner, toCorner, i, NearRight[i], FarRight[i], false, cost);
				}
			}
		}
		Depth--;
	} else {
		Vector3 toGoal = Brain->Goal.Position;
		toGoal.Subtract(nearCorner);
		if (SafeNormalize(toGoal)) {
			float turn = fabsf(toGoal.x * toCorner.z - toGoal.z * toCorner.x);
			if (blocked)
				turn += 1.0f;
			cost += turn;
		}
		if (cost < BestCost) {
			BestCost = cost;
			BestPoint = FirstPoint;
		}
	}
}

// 10 variants: registers, the test of Line.IsValid() (ours compares through a pointer) and the order of the terms of the two
// flat products differ. The calls and the control flow are the same.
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
		InWay.Obstacles[i]->FUN_004fcfb0(InWay.Times[i], pathDirection, HalfWidth + PassingMargin,
			NearLeft[i], FarLeft[i], NearRight[i], FarRight[i]);
		if (IsBesideLeft(position, FarLeft[i], NearLeft[i])) {
			if (Dist2(position, FarLeft[i]) < 3.0f)
				FarLeft[i] = position + Direction * 3.0f;
			NearLeft[i] = FarLeft[i];
		}
		if (IsBesideRight(position, FarRight[i], NearRight[i])) {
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
				float distance = Brain->Line.GetDistance(nearCorner);
				if (distance < 2.0f)
					cost = (2.0f - distance) * 0.5f;
			}
			if (Brain->Line.IsValid())
				GetPathDistance(nearCorner);
			float dx = nearCorner.x - position.x;
			float dz = nearCorner.z - position.z;
			if (dx * direction.x + dz * direction.z > 0.0f && Dist2(position, farCorner) > 9.0f) {
				int point = FindPathPoint(nearCorner);
				const Vector3 &pathPoint = Path[point];
				const Vector3 &pathDirection = PathDirections[point];
				float x = nearCorner.x - pathPoint.x;
				float z = nearCorner.z - pathPoint.z;
				float cross = x * pathDirection.z - z * pathDirection.x;
				if (side > 0)
					cross *= -1.0f;
				if (cross < 0.0f && !FindObstacle(position, pathPoint, HalfWidth + ObstructionMargin, i)) {
					nearCorner = farCorner = pathPoint;
				} else if (FindObstacle(position, nearCorner, HalfWidth + ObstructionMargin, i))
					continue;
				FirstPoint = nearCorner;
				FirstPoint = nearCorner;
				FindWay(position, ahead, i, nearCorner, farCorner, side == 0, cost);
			}
		}
	}

	if (BestCost != FLT_MAX) {
		Goal.Position.Set(BestPoint);
		Goal.Direction.Set(PathDirections[FindPathPoint(Goal.Position)]);
	}
}
