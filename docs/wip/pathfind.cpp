// Not exact: two functions of src/mcai/pathfind.cpp. First versions, no variants were tried: CRLRecurse differs from +0x142 (the copy of
// the list that was found), CalcRoadList from +0x2A.
#include "mcai/pathfind.h"
#include "mcai/railnetwork.h"
#include "mcai/steersource.h"
#include "core/output.h"

static bool DebugPathFind;	// 0x0069907C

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
			&& next->Type != aiRoad::TYPE_FREEWAY && current + 2 < MaxSegments && current < 16)
			CRLRecurse(to, first, current + 1, all);
	}
	road->ClearFlag(aiRoad::FLAG_VISITED);
}

// Looks from both ends and takes the way with fewer roads.
// 0x004BA320
int aiPathFind::CalcRoadList(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first, bool all, bool quitOnError)
{
	int i;
	Found->Clear();
	Found2->Clear();
	Last = -1;

	aiSteerSegment start;
	start.Copy(Segments[first]);
	aiSteerSegment end;
	end.SetRoad(to, speed, unknown00);
	Segments[first].Copy(end);
	CRLRecurse(from, first, first, all);
	int last = Last;
	Segments[first].Copy(start);
	if (last != -1) {
		for (i = first; i <= last; i++)
			Found2[i].Copy(Found[first + last - i]);
		Found2[first].Copy(start);
	}

	Last = -1;
	CRLRecurse(to, first, first, all);
	if (Last == -1 && last == -1) {
		Errorf("aiStateDrive:UpdateSegmentBufsfer - didn't find road route between isects");
		if (quitOnError)
			Quitf("aiPathFind:CalcRoadList - calc road list failed, isect 'ukn' to '%s' %d", to->Name, RAILNETWORK->GetIndex(to));
		Segments[first + 1].SetRoad(to, speed, unknown00);
		return first + 1;
	}
	if (Last == -1 || (last != -1 && Last >= last)) {
		for (i = first; i <= last; i++)
			Segments[i] = Found2[i];
		Last = last;
	} else {
		int found = Last;
		for (i = first; i <= found; i++)
			Segments[i] = Found[i];
		Last = found;
	}
	Segments[Last].SetRoad(to, speed, unknown00);
	return Last;
}
