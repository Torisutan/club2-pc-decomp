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

// Two instructions stand elsewhere: before the first loop the exe loads RAILNETWORK->Rails after EndNode, Backward and road->Rails, we do before.
// The form with GetRail in both branches is what gives the registers of the second loop. 11 variants.
// Round 9 (7 more): sides of ==, order of the two conditions, if (Backward), Rails[...]: no change or worse.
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
