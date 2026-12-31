#include "mcgame/pickupmgr.h"

// LINK merged this with vehChassis::Init.
// 0x00569AB0
void mcPowerUpMgr::Load(const char *name)
{
	SetName(name);
	Unknown08 |= 1;
	parFileIO::Load();
}
