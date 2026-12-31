// The function of src/mcped/pedmgr.cpp that does not match yet.
#include "mcped/pedmgr.h"

#include "data/random.h"
#include "mcai/feedroadmanager.h"
#include "mcped/ped.h"

// The same instructions, but "this" is in EDI, and the road and the rail are in ESI: the exe has them the other way round. 9 variants.
// 0x00541130
void mcPedMgr::AddPeds(int count, bool anywhere)
{
	if (anywhere)
		FeedRoads->FindAll();
	if (!FeedRoads->HasRoads())
		return;
	int added = 0;
	if (count == 0)
		return;
	int tries = count * 12;
	for (int i = 0; i < tries; i++) {
		int road = FeedRoads->GetRoad();
		if (road == -1)
			break;
		mcPed *ped = GetFree();
		if (!ped)
			break;
		unsigned short rail = FindEmptiestRail(RAILNETWORK->GetRoad(road));
		if (rail != 0xffff) {
			float part = Random.frand();
			if (CanAppear(rail, part, !anywhere)) {
				ped->Activate(Types[irand() % 2], rail, part);
				added++;
			}
		}
		if (added >= count)
			break;
	}
}
