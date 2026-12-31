// Not exact yet. The other functions are in src/mcfe/hub.c.
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcgame/mcdata.h"
#include "ui/variable.h"

// 0x0041A5D0. Only the registers of three variables differ: the exe has type in edi, powerups in ebp and team on the stack, this code has team in
// ebp, powerups in edi and type on the stack. 10 variants tried (order of the locals, else and switch for the type).
void mcFEHub::CreateMatch()
{
	mcFEHubWidgets *widgets = Widgets;
	int hook = -1;
	int race = -1;
	int team = -1;
	int timeOfDay = 1;
	int weather = 0;
	int powerups = 0;
	int cars = mcFeInternet::CARS_ALL;
	HasPassword = false;
	KeepConditions = widgets->IsRaceCustomized->GetInteger() != 0;
	int type = widgets->ArcadeRaceType->GetInteger();
	if (type == 3) {
		team = 0;
		switch (widgets->BattleMode->GetInteger()) {
			case mcRaceConfig::TYPE_CTF:
				type = 5;
				break;
			case mcRaceConfig::TYPE_DETONATE:
				type = 6;
				break;
		}
		race = widgets->Race->GetInteger();
		powerups = 1;
	}
	if (type == 1) {
		race = widgets->Race->GetInteger();
		hook = widgets->RaceHookmen->GetInteger();
	} else if (type == 0) {
		race = widgets->Race->GetInteger();
	}
	if (KeepConditions) {
		cars = widgets->AllowedCars->GetInteger();
		team = widgets->TeamMode->GetInteger();
		timeOfDay = widgets->TimeOfDay->GetInteger();
		weather = widgets->Weather->GetInteger();
		powerups = widgets->PowerUpsMode->GetInteger();
		HasPassword = widgets->EntryType->GetInteger() == 2;
	}
	NextRace.AllowedCars = cars;
	mcFeInternet::CreateMatch(widgets->City->GetInteger(), type, hook, race, team, timeOfDay, weather, powerups, cars, HasPassword,
		widgets->NetworkNumberOfPlayers->GetInteger());
}
