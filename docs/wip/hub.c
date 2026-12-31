// Not exact yet. The other functions are in src/mcfe/hub.c.
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/names.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "mcgame/pcoptions.h"
#include "mcraceed/raceeditor.h"
#include "ui/variable.h"
#include "vector/mathutil.h"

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

// 0x0041CA80. One pair of instructions is in the other order: for PowerUpsMode the exe loads the widget before it pushes the value. 14 variants
// tried (the audio driver with and without a local, a reference to NextRace, KeepConditions as an int).
void mcFEHub::WriteSettings()
{
	mcFEHubWidgets *widgets = Widgets;
	WriteOptions();
	widgets->City->SetInteger(NextRace.City);
	widgets->NumberOfPlayers->SetInteger(Clamp(NextRace.NumPlayers, 0, 1));
	widgets->NetworkNumberOfPlayers->SetInteger(NextRace.NumPlayers);
	widgets->RaceEditorRace->SetInteger(EditorRaceIndex % mcEditorRaces::RacesPerCity);
	widgets->IsRaceCustomized->SetInteger(KeepConditions ? 1 : 0);
	widgets->VoiceVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Speech] + 0.3f));
	widgets->SfxVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Effects] + 0.3f));
	widgets->PlayerVehicleVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Engine] + 0.3f));
	widgets->MusicVolume->SetInteger((int)(mcFeNames::VolumeSteps * Options.VolumeSettings[mcVolumeGroup::Music] + 0.3f));
	const char *driver = PCOptions.GetAudioDriver();
	widgets->StereoMono->SetInteger(AUDIOMGR->FindDevice(0, driver));
	widgets->TimeOfDay->SetInteger(NextRace.TimeOfDay);
	widgets->Weather->SetInteger(NextRace.Weather);
	widgets->Traffic->SetInteger(NextRace.AmbientDensity);
	widgets->Pedestrians->SetInteger(NextRace.PedestrianDensity);
	widgets->Cops->SetInteger(NextRace.Unknown014);
	widgets->PowerUpsMode->SetInteger(NextRace.Difficulty);
	widgets->AllowedCars->SetInteger(NextRace.AllowedCars);
	widgets->TimeLimit->SetInteger(NextRace.TimeLimit);
	widgets->AIOpponentsOnOff->SetInteger(NextRace.Unknown163);
	widgets->TeamMode->SetInteger(NextRace.Teams);
	widgets->DevPeds->SetInteger(DevPeds);
	widgets->DevProps->SetInteger(DevProps);
	widgets->DevTraffic->SetInteger(DevTraffic);
	widgets->DevAI->SetInteger(DevAI);
	widgets->DevCPVs->SetInteger(DevCpvs);
	widgets->DevResources->SetInteger(NextRace.UseResources);
	widgets->DevMenus->SetInteger(NextRace.Unknown167);
}
