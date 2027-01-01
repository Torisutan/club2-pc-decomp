// Not exact: one function of src/mcaudio/impactsound.c.
#include "mcaudio/impactsound.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/new.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"

// 4 lines, scheduling only (+0x72): retail loads 0.2 before the loop counter's add and compare, ours after them.
// 3 variants: no change.
// Round 10, 7 variants: 0.2f first, a local for the volume, chained assignments: 4 lines; Max before Min 12, (i + 1) * (1 / 3) and NumFillers first 14.
// Limit reached.
// 0x0052CB90
void mcImpactSound::Init()
{
	if (Prop)
		Group = AUDIOMGR->ImpactGroup;
	else
		Group = AUDIOMGR->CarImpactGroup;
	Unknown50 = 1.0f;
	Unknown54 = 0.0f;
	WasHit = false;

	for (int i = 0; i < NumLevels; i++) {
#line 79
		Levels[i].Sound = NEW mcImpactSoundFx;
		Levels[i].MinVolume = i * (1.0f / 3.0f) + 0.2f;
		Levels[i].MaxVolume = i * (1.0f / 3.0f) + 1.0f / 3.0f;
		Levels[i].NumFillers = i;
	}

	Levels[Small].Sound->Init(2, 0);
	Levels[Small].Sound->SetRadius(10.0f, 40.0f);
	Levels[Small].Sound->AddSound("impacts:impact_small");
	Levels[Small].Sound->AddSound("impacts:impact_small_02");
	Levels[Small].MaxForce = 20000.0f;

	Levels[Medium].Sound->Init(2, 0);
	Levels[Medium].Sound->SetRadius(15.0f, 50.0f);
	Levels[Medium].Sound->AddSound("impacts:impact_med");
	Levels[Medium].Sound->AddSound("impacts:impact_med_02");
	Levels[Medium].MaxForce = 50000.0f;

	Levels[Large].Sound->Init(3, 0);
	Levels[Large].Sound->SetRadius(20.0f, 50.0f);
	Levels[Large].Sound->AddSound("impacts:impact_large");
	Levels[Large].Sound->AddSound("impacts:impact_large_02");
	Levels[Large].Sound->AddSound("impacts:impact_large_03");
	Levels[Large].MaxForce = 80000.0f;

#line 104
	FillerSound = NEW mcImpactSoundFx;
	FillerSound->Init(4, 0);
	FillerSound->SetRadius(15.0f, 50.0f);
	FillerSound->AddSound("impacts:impact_sweetner_01");
	FillerSound->AddSound("impacts:impact_sweetner_02");
	FillerSound->AddSound("impacts:impact_sweetner_03");
	FillerSound->AddSound("impacts:impact_sweetner_04");
#line 111
	GlassSound = NEW mcImpactSoundFx;
	GlassSound->SetRadius(15.0f, 50.0f);
	GlassSound->Init(2, 0);
	GlassSound->AddSound("impacts:impact_sweetner_glass_01");
	GlassSound->AddSound("impacts:impact_sweetner_glass_02");
#line 116
	RoofSound = NEW mcImpactSoundFx;
	RoofSound->Init(1, 0);
	RoofSound->AddSound("impacts:car_top");

	HasGlass = true;
	OnRoof = true;
	ScrapeMinSpeed = 5.0f;
	ScrapeMinVolume = 0.3f;
	ScrapeMaxVolume = 0.7f;
	ScrapeMinFrequency = 0.6f;
	ScrapeMaxFrequency = 1.0f;
	ScrapeVolumeSpeed = 50.0f;
	ScrapeFrequencySpeed = 100.0f;

#line 130
	ExplosionSound = NEW mcImpactSoundFx;
	ExplosionSound->SetRadius(15.0f, 50.0f);
	ExplosionSound->Init(1, 0);
	ExplosionSound->AddSound("impacts:explosion_1");

#line 137
	ScrapeControl = NEW snd3DControl("surfaces:scrape_center");
	ScrapeControl->SetGroup(Group);
}
