// The function of src/mcai/statepatrol.cpp that does not match yet, with the includes that it adds to that file.
#include "mcai/opponent.h"

static float StopMargin = 5.0f;                          // 0x006629B8
static float LookAhead = 7.5f;                           // 0x006629BC
static float MinSpeed = 30.0f;                           // 0x006629C4, miles per hour
static float MaxSpeed = 45.0f;                           // 0x006629C8

// 10 variants: only the order of the factors of the products of way and offset, of the last dot product, and of size.y +
// HalfLength (retail loads HalfLength first) differ, and where halfWidth is stored.
// Along the rail, and not closer to whoever is in front than the car can stop.
// 0x004C1ED0
bool aiStatePatrol::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	if (!Update())
		return false;
	aiRail *rail = RAILNETWORK->GetRail(Rail);
	aiRailNode *node = RAILNETWORK->GetNode(rail->EndNode);
	aiOpponent *opponent = Brain->GetOpponent();
	Vector3 way = node->Position;
	way.Subtract(Brain->GetPosition());
	float distance = way.Mag();
	float scale = distance > 0.001f ? 1.0f / distance : 0.0f;
	way.Scale(scale);
	if (distance > LookAhead) {
		position.Lerp(LookAhead / distance, Brain->GetPosition(), node->Position);
		float part = RAILNETWORK->FindPart(Rail, position);
		RAILNETWORK->GetPosition(RAILNETWORK->GetRail(Rail), part, position);
		RAILNETWORK->GetDirection(RAILNETWORK->GetRail(Rail), part, direction);
		direction.Normalize();
		way = position;
		way.Subtract(Brain->GetPosition());
		way.Normalize();
	} else {
		position = node->Position;
		direction = node->Direction;
		if (node->Flags & aiRailNode::FLAG_WAIT)
			position.Subtract(direction * (opponent->HalfLength + 2.0f));
	}

	distance = sqrtf(Dist2(node->Position, Brain->GetPosition()));
	if ((node->Flags & aiRailNode::FLAG_WAIT) && distance < 60.0f) {
		if (distance < LookAhead + LookAhead) {
			speed = 0.0f;
		} else {
			float limit = rail->SpeedLimit * 0.1f;
			if (MaxSpeed < limit)
				limit = MaxSpeed;
			speed = limit * (0.5f * 0.44704f);
		}
	} else {
		speed = rail->SpeedLimit * 0.1f + 3.0f * 0.44704f;
		speed = Clamp(speed, MaxSpeed * 0.44704f, MinSpeed * 0.44704f);	// the wrong way round
	}

	float halfWidth = opponent->HalfWidth + 1.0f;
	aiObstacle *closest = 0;
	float look = StopMargin + 20.0f;
	float closestDistance = look * look;
	for (int i = 0; i < opponent->Nearby.Count; i++) {
		aiObstacle *obstacle = opponent->Nearby.Obstacles[i];
		Vector3 offset = obstacle->GetObstacleMatrix().d;
		offset.Subtract(Brain->GetPosition());
		float obstacleDistance = offset.x * offset.x + offset.z * offset.z;
		if (obstacleDistance < closestDistance && way.x * offset.x + way.z * offset.z > 0.0f) {
			const Vector3 &backward = obstacle->GetObstacleMatrix().c;
			float cosine = fabsf(way.x * backward.x + way.z * backward.z);
			Vector2 size;
			obstacle->GetSize(size);
			float side = fabsf(offset.z * way.x - way.z * offset.x);
			if (side < size.x * cosine + (1.0f - cosine) * size.y + halfWidth) {
				closestDistance = obstacleDistance;
				closest = obstacle;
			}
		}
	}
	if (closest) {
		Vector3 stop = closest->GetObstacleMatrix().d;
		Vector2 size;
		closest->GetSize(size);
		float length = size.y + opponent->HalfLength + StopMargin;
		stop.Subtract(way * length);
		float part = RAILNETWORK->FindPart(Rail, stop);
		RAILNETWORK->GetPosition(RAILNETWORK->GetRail(Rail), part, position);
		RAILNETWORK->GetDirection(RAILNETWORK->GetRail(Rail), part, direction);
		direction.Normalize();
		aiObstacle *obstacle = opponent;
		const Vector3 &backward = obstacle->GetObstacleMatrix().c;
		const Vector3 &closestBackward = closest->GetObstacleMatrix().c;
		if (backward.Dot(closestBackward) < 0.0f) {
			speed = 0.0f;
			return true;
		}
		speed = closest->GetVelocity().Mag();
	}
	return true;
}
