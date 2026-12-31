// The file name and the names of the functions here are in the messages, the other names are ours.
#include "mcai/manager.h"

#include "core/output.h"

enum {
	MAX_COPS = 16,
	MAX_HELICOPTERS = 4,
	MAX_AREAS = 2
};

static aiCopHelicopter *Helicopters[MAX_HELICOPTERS];
static aiCop *Cops[MAX_COPS];
static int NumAreas;
static mcAutoCopNode *Areas[MAX_AREAS];
static int NumCops;
static int NumHelicopters;

// 0x004AA290
bool aiCopMgr::AddCop(aiCop *cop)
{
	if (NumCops < MAX_COPS) {
		Cops[NumCops++] = cop;
		return true;
	}
	Quitf("aiCopMgr:AddCop - too many cops");
	return false;
}

// 0x004AA890
bool aiCopMgr::AddCop(aiCopHelicopter *helicopter)
{
	if (NumHelicopters < MAX_HELICOPTERS) {
		Helicopters[NumHelicopters++] = helicopter;
		return true;
	}
	Errorf("aiCopMgr:AddCop - too many helicopters");
	return false;
}

// 0x004AA980
bool aiCopMgr::AddRespawnImmuneArea(mcAutoCopNode *area)
{
	if (NumAreas < MAX_AREAS) {
		Areas[NumAreas++] = area;
		return true;
	}
	Errorf("aiCopMgr:AddRespawnImmuneArea - too many areas");
	return false;
}
