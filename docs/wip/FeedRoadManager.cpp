// The rest of src/mcai/FeedRoadManager.cpp.
#include "mcai/feedroadmanager.h"
#include <float.h>
#include "data/random.h"
#include "mcai/railnetwork.h"
#include "mcgame/mcdata.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"

// Not exact: the store of the vtable and of Unknown10 come before the push of the line number in the exe. 5 versions tried.
// Another 4: no change.
// 0x005018A0
FeedRoadManager::FeedRoadManager(int kind) : Unknown10(0)
{
	Kind = kind;
	NumPlayers = 0;
#line 23
	Views = NEW aiFeedView[MaxPlayers];
	Reset();
	for (int i = 0; i < NumLists; i++)
		Roads[i].Resize(100);
	NumTested = 0;
	Current = 0;
	Pass = 0;
	MaxTested = 12;
	Unknown10 = 8;
	MaxVisible = 14;
}
