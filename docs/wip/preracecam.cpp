// Not exact yet, so not part of src/. Belongs into src/mcgame/preracecam.cpp, before GetSmoothed (0x00496EF0).
// It needs data/string.h (formatf) and gfx/pipeline.h (RequestScreenShot).

#include "data/string.h"
#include "gfx/pipeline.h"
#include "core/output.h"

// One instruction is at another place: retail stores the "c:\\" of dir just before the call of formatf, we do it before the rest of dir is cleared.
// Tried: the other order of dir and name, a const dir, a list of characters, strcpy after memset, "" or { 0 }, a local for the name of the race.
// Round 9: 3 more without effect: a reference to CurrentRace, &dir[0], dir before name.
// 0x00496EA0
void TakeScreenShot()
{
	char name[130];
	char dir[40] = "c:\\";
	formatf(name, sizeof(name), "%s%s.bmp", dir, CurrentRace.RaceName);
	RequestScreenShot(name);
}
