// "Patrol" is what GetName returns. The file name and the other names are ours.
#include "mcai/state.h"
#include "data/random.h"
#include "mcai/brain.h"
#include "mcai/distance.h"
#include "mcai/railnetwork.h"

static float NodeRadius = 10.0f;                         // 0x006629C0

// 0x004C1DB0
aiStatePatrol::aiStatePatrol(aiBrain *brain) : aiState(brain)
{
	Rail = NoRail;
}

// 0x004C1DD0
const char *aiStatePatrol::GetName()
{
	return "Patrol";
}

// Takes the rail of this road that begins closest to the car.
// 0x004C1DE0
void aiStatePatrol::Enter()
{
	const Vector3 &position = Brain->GetPosition();
	int rail = RAILNETWORK->FindRail(position);
	if (rail < 0)
		return;
	Rail = rail;
	unsigned short best = rail;
	float bestDistance = 999999.0f;
	aiRail *first = RAILNETWORK->GetRail(Rail);
	aiRoad *road = RAILNETWORK->GetRoad(first->Road);
	for (int i = 0; i < road->NumRails; i++) {
		unsigned short index = road->Rails[i];
		aiRail *other = RAILNETWORK->GetRail(index);
		if (other->Flags & 0xc)
			continue;
		float distance = Dist2(position, RAILNETWORK->GetNode(other->StartNode)->Position);
		if (distance < bestDistance) {
			bestDistance = distance;
			best = index;
		}
	}
	Rail = best;
}

// Goes on to the next rail at the end of this one.
// 0x004C2540
bool aiStatePatrol::Update()
{
	if (Rail == NoRail)
		return false;
	aiRailNode *node = RAILNETWORK->GetNode(RAILNETWORK->GetRail(Rail)->EndNode);
	float distance = node->Position.FlatDist2(Brain->GetPosition());
	if (NodeRadius * NodeRadius < distance)
		return true;
	if (node->NumRails < 1) {
		Rail = NoRail;
		return false;
	}
	if ((node->Flags & aiRailNode::FLAG_WAIT) && (distance > 16.0f || Brain->GetSpeed() > 30.0f * 0.44704f))
		return true;
	Rail = node->FirstRail + node->NumRails * (Random.irand() & 0xff) / 256;
	return true;
}
