#include "mcaudio/citywalla.h"
#include "core/new.h"
#include "core/output.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcmusic.h"
#include "mcaudio/mcvolumegroup.h"
#include "mclevel/level.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"

// 0x00534440
void mcCityWalla::Stop()
{
	if (Control)
		Control->Stop();
}

// 0x00534450
void mcCityWalla::UnloadRace()
{
	delete Control;
	Control = 0;
}

// 0x00534470
void mcCityWalla::Reset()
{
	Stop();
	Hood = -1;
	Unknown10 = 1.5f;
}

// 0x00534490
void mcCityWalla::LoadRace(sndBank *bank)
{
#line 76
	Control = NEW sndControl;
	Control->SetGroup(AUDIOMGR->WallaGroup);
	for (int i = 0; i < Playlists.GetCount(); i++) {
		if (Playlists[i])
			Playlists[i]->AddStreams(bank, false);
	}
	Hood = -1;
	Unknown10 = 1.5f;
}

// 0x00534690
mcCityWalla::mcCityWalla()
{
	Control = 0;
	Playlists.SetCount(LEVEL->NumHoods);
	for (int i = 0; i < LEVEL->NumHoods; i++) {
		char name[64];
		formatf(name, sizeof(name), "hood/%s", LEVEL->Hoods[i].Name);
#line 34
		Playlists[i] = NEW mcPlaylist;
		if (!Playlists[i]->Load(name)) {
			delete Playlists[i];
			Playlists[i] = 0;
		}
	}
	Unknown10 = 0.0f;
	Hood = -1;
}

// 0x00534770
mcCityWalla::~mcCityWalla()
{
	for (int i = 0; i < Playlists.GetCount(); i++) {
		delete Playlists[i];
		Playlists[i] = 0;
	}
	delete Control;
	BANKMGR->Unload("walla");
}
