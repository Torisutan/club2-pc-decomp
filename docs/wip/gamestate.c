// For src/mcgame/gamestate.c. The logic is complete; about 47 lines of the disassembly differ. Retail keeps separate pointers into the
// two races in the loops over Hoods and Hookmen, and computes the distance between the races again for the loop over the
// players; our build computes it once and needs four more bytes of stack. Tried: references, pointers and accessors to
// CurrentRace, separate loop counters, [2][8] for Hoods.

#include "mcgame/gamestate.h"
#include "core/new.h"
#include "core/output.h"
#include "core/time.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/shiplist.h"
#include "data/timemgr.h"
#include "data/timer.h"
#include "gfx/bitmap.h"
#include "gfx/image.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/update.h"
#include "input/forcefeedback.h"
#include "input/keyboard.h"
#include "input/pad.h"
#include "mclevel/level.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcgame/control.h"
#include "mcgame/game.h"
#include "mcgame/layermgr.h"
#include "mcgame/loadscreen.h"
#include "mcgame/netmgr.h"
#include "mcgame/pausemenu.h"
#include "mcgame/playermgr.h"
#include "mcgame/progressmanager.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mcgame/replaymgr.h"
#include "mchud/popup.h"
#include "memory/allocator.h"
#include "text/stringtable.h"
#include <stdlib.h>
#include <string.h>

static unsigned int TotalLoadTime;                       // 0x00692EA0
static unsigned int LoadCount;                           // 0x00692E9C
static unsigned int WorstLoadTime;                       // 0x00692E98
static unsigned int BestLoadTime = 99999;                // 0x006622B4

// Shows how the heap is used in builds with more checks; nothing here. Our name.
void DisplayHeap();

// Round 8: 12 variants (own loop counters, swapped operands, pointers or references to Hoods, Hookmen and CurrentRace, inline getters):
// none better than 47 lines; frame 0x2C for 0x28. First difference: in the loop over Hoods retail steps a pointer into CurrentRace.Hoods
// for the first two of eight compares. Limit reached.
// 0x00403B80
void mcGameState::LoadRace(bool newRace)
{
	unsigned int start = coreGetTime();
	if (datArgParser::Get("leaktest")) {
		TestLeaks();
		exit(0);
	}
	DisplayHeap();
	if (NETMGR->IsActive())
		NETMGR->Virtual70();

	mcLayerMgr *layers = mcLayerMgr::Get();
	mcRaceConfig *next = newRace ? &NextRace : &CurrentRace;
	if (next->Unknown158 || CurrentRace.Unknown159)
		next->ChooseLoadingScreen();

	// Find out which layers have to go.
	bool city = !layers->GetLayer(mcLayerMgr::LAYER_CITY)->IsLoaded();
	bool cpvs = !layers->GetLayer(mcLayerMgr::LAYER_CPVS)->IsLoaded();
	bool conditions = !layers->GetLayer(mcLayerMgr::LAYER_CONDITIONS)->IsLoaded();
	bool ambients = !layers->GetLayer(mcLayerMgr::LAYER_AMBIENTS)->IsLoaded();
	bool race = !layers->GetLayer(mcLayerMgr::LAYER_RACE)->IsLoaded();

	if (CurrentRace.City != next->City)
		city = true;
	int i;
	for (i = 0; i < 16; i++) {
		if (CurrentRace.Hoods[i] != next->Hoods[i])
			city = true;
	}
	if (State == STATE_FRONTEND && next->Unknown159)
		city = true;
	if (city) {
		ambients = true;
		conditions = true;
		cpvs = true;
		race = true;
	}
	if (CurrentRace.UseCpvs != next->UseCpvs)
		cpvs = true;
	if (CurrentRace.Unknown162 != next->Unknown162 || (!CurrentRace.AmbientDensity && next->AmbientDensity) || (CurrentRace.AmbientDensity && !next->AmbientDensity))
		ambients = true;
	if (CurrentRace.Unknown161 != next->Unknown161)
		ambients = true;
	if (CurrentRace.Unknown159 != next->Unknown159)
		ambients = true;
	if (CurrentRace.Unknown164 != next->Unknown164 || (!CurrentRace.PedestrianDensity && next->PedestrianDensity) || (CurrentRace.PedestrianDensity && !next->PedestrianDensity))
		ambients = true;
	if (ambients) {
		race = true;
		conditions = true;
	}
	if (CurrentRace.TimeOfDay != next->TimeOfDay || CurrentRace.Weather != next->Weather) {
		race = true;
		conditions = true;
		ambients = true;
		cpvs = true;
		city = true;
	}
	if (strcmp(CurrentRace.RaceName, next->RaceName) != 0)
		race = true;
	if (CurrentRace.RaceType != next->RaceType)
		race = true;
	if (next->Unknown039 && CurrentRace.Unknown159)
		race = true;
	if (!race && CurrentRace.RaceType == 1) {
		if (CurrentRace.NumHookmen != next->NumHookmen)
			race = true;
		else
			for (i = 0; i < CurrentRace.NumHookmen; i++) {
				if (CurrentRace.Hookmen[i] != next->Hookmen[i])
					race = true;
			}
	}
	if (CurrentRace.Unknown039 && CurrentRace.Unknown038 != next->Unknown038)
		race = true;
	if (CurrentRace.NumPlayers != next->NumPlayers)
		race = true;
	if (!race) {
		for (i = 0; i < next->NumPlayers; i++) {
			const mcRaceConfig::Player &player = CurrentRace.Players[i];
			const mcRaceConfig::Player &nextPlayer = next->Players[i];
			if (player.Car != nextPlayer.Car)
				race = true;
			if (player.Paint != nextPlayer.Paint)
				race = true;
		}
	}
	if (race && datArgParser::Get("forceunloadambients")) {
		conditions = true;
		ambients = true;
	}

	bool changed = race || city || conditions || ambients || cpvs;
	if (changed)
		layers->GetLayer(mcLayerMgr::LAYER_RACE)->DisplayLoadingScreen(mcLayer::TEXT_NONE, true);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_FRONTEND);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE_EDITOR);
	layers->UnloadIfLoaded(mcLayerMgr::LAYER_CAR_VIEWER);
	if (race)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_RACE);
	if (conditions)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CONDITIONS);
	if (ambients)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_AMBIENTS);
	if (cpvs)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CPVS);
	if (city)
		layers->UnloadIfLoaded(mcLayerMgr::LAYER_CITY);

	if (newRace)
		mcConfig::StartRace();
	SetRaceFrameRate();
	datShiplist::SetSection(":LOADING_SCREENS");
	if (!datArgParser::Get("noloadthread") && changed) {
		StartLoadingIcon();
		NETMGR->LoadingScreenAnimates = true;
	} else
		NETMGR->LoadingScreenAnimates = false;
	gfxPruneModels();
	gfxPruneTextures();

	datShiplist::SetSection(":LAYER_CITY");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CITY);
	datShiplist::SetSection(":LAYER_CPVS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CPVS);
	datShiplist::SetSection(":LAYER_AMBIENTS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_AMBIENTS);
	datShiplist::SetSection(":LAYER_CONDITIONS");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_CONDITIONS);
	datShiplist::SetSection(":LAYER_RACE");
	layers->LoadIfNeeded(mcLayerMgr::LAYER_RACE);

	unsigned int time = coreGetTime() - start;
	TotalLoadTime += time;
	LoadCount++;
	if (time > WorstLoadTime)
		WorstLoadTime = time;
	if (time < BestLoadTime)
		BestLoadTime = time;
	Displayf("*** END LOAD - %d ms (%d avg, %d worst, %d best)", time, TotalLoadTime / LoadCount, WorstLoadTime, BestLoadTime);
	CurrentRace.Print();
	datShiplist::SetSection(":GAMEPLAY");
}
