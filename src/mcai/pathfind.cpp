#include "mcai/pathfind.h"

#include "core/output.h"
#include "mcai/railnetwork.h"
#include "mcai/steersource.h"

static bool DebugPathFind;                               // 0x0069907C

// 0x004BA0F0
void aiPathFind::Init(aiSteerSegment *segments, aiSteerSegment *found, aiSteerSegment *found2, int maxSegments)
{
	Segments = segments;
	Found = found;
	Found2 = found2;
	Last = 0;
	MaxSegments = maxSegments;
}

// 0x004BA120
void aiPathFind::CRLRecurse(aiRoad *to, int first, int current, bool all)
{
	aiRoad *road = Segments[current].GetRoad();
	int numNeighbors = road->NumNeighbors;
	road->SetFlag(aiRoad::FLAG_VISITED);
	if (DebugPathFind) {
		Displayf("aiStateDrive:CRLRecurse - current '%s'", road->Name);
		Displayf("aiStateDrive:CRLRecurse - neighbors %d", numNeighbors);
	}
	for (int i = 0; i < numNeighbors; i++) {
		aiRoad *next = RAILNETWORK->GetRoad(road->Neighbors[i]);
		if (DebugPathFind)
			Displayf("aiStateDrive:CRLRecurse - next '%s'", next->Name);
		Segments[current + 1].SetRoad(next);
		if (current > first && Segments[current + 1].GetRoad() == Segments[current - 1].GetRoad())
			continue;
		if (next == to) {
			road->ClearFlag(aiRoad::FLAG_VISITED);
			if (Last < 0 || current + 1 < Last) {
				current++;
				for (int j = first; j <= current; j++)
					Found[j].Copy(Segments[j]);
				Last = current;
			}
			return;
		}
		if (!(next->Flags & aiRoad::FLAG_VISITED) && (all || next->HasRails()) && next->Type != aiRoad::TYPE_INTERSECTION
			&& next->Type != aiRoad::TYPE_FREEWAY && MaxSegments > current + 2 && current < 16)
			CRLRecurse(to, first, current + 1, all);
	}
	road->ClearFlag(aiRoad::FLAG_VISITED);
}

// 0x004BA310
aiPathFind::aiPathFind()
{
	Init(0, 0, 0, 0);
}

