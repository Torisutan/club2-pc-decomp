// The file name is ours.
#include "mchud/hudLapCounter.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

// 0x004A3100
void hudLapCounter::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "lap_counter");
	char file[100];
	formatf(file, sizeof(file), "lap_counter_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	NumLaps = Race->NumLaps;
	LapStart = 0.0f;
	LapTime = 0.0f;
	BestTime = 10000.0f;
	LastLap = 1;
	Lap = 1;
	SetReady(true);
}

// 0x004A31E0
void hudLapCounter::Reset()
{
	LapStart = 0.0f;
	LapTime = 0.0f;
	BestTime = 10000.0f;
	LastLap = 1;
	Lap = 1;
	NewBest = false;
}

// 0x004A3210
void hudLapCounter::Update()
{
	hudElement::Update();
	if (NumLaps > 1) {
		float lapTime = 10000.0f;
		float time = RACESTATE->Time;
		mcPlayerProgress *progress = &Race->Players[Player];
		Lap = progress->LapsLeft > 0 ? NumLaps - progress->LapsLeft + 1 : NumLaps;
		if (Lap != LastLap && time > 1.0f) {
			Displayf("Current: %d, Last: %d", Lap, LastLap);
			lapTime = time - LapStart;
			LapStart = time;
		}
		if (!RACEMGR->Race->Players[Player].Finished && (RACESTATE->State == 4 || RACESTATE->State == 5))
			LapTime = time - LapStart;
		else
			lapTime = LapTime;
		if (Lap > 1) {
			if (lapTime < BestTime) {
				BestTime = lapTime;
				NewBest = true;
			} else
				NewBest = false;
			LastLap = Lap;
		}
	}
}

// 0x004A3340
void hudLapCounter::UpdateSecondPosition()
{
	if (Hud) {
		Hud->GetAnchor(Anchor, SecondX, SecondY);
		SecondX += SecondOffsetX;
		SecondY += SecondOffsetY;
	} else {
		SecondX = SecondOffsetX;
		SecondY = SecondOffsetY;
	}
}

// 0x004A33A0
void hudLapCounter::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
	parser.AddValue("SecondXPos", &SecondOffsetX);
	parser.AddValue("SecondYPos", &SecondOffsetY);
}

// 0x004A33F0
void hudLapCounter::AfterLoad()
{
	hudElement::AfterLoad();
	UpdateSecondPosition();
}

// 0x004A3400
hudLapCounterShared::hudLapCounterShared() : RegularColor(0.5f, 0.5f, 0.5f, 0.8f)
{
	LoadOnce("lapcounter");
}

// 0x004A3460
hudLapCounterSharedNumViewports::hudLapCounterSharedNumViewports()
{
	DescScale = 0.5f;
	MainScale = 1.0f;
}

// 0x004A3490
hudLapCounter::hudLapCounter()
{
	Font = 0;
	SecondX = 0;
	SecondY = 0;
	SecondOffsetX = 0;
	SecondOffsetY = 0;
	Race = 0;
	SetFormat();
	NewBest = false;
	BestTime = 10000.0f;
}

// 0x004A3580
hudLapCounter::~hudLapCounter()
{
	txtFreeFontTex(Font);
}

// 0x004A3A40
void hudLapCounter::PositionChanged()
{
	UpdateSecondPosition();
}

// 0x004A3330
void hudLapCounter::ResetFormat()
{
	SetFormat();
}

// 0x004A2CA0
void hudLapCounter::SetFormat()
{
	Format.SetBox(0, 300, 0, 200);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A4250
void hudLapCounterShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
}

// 0x004A3C50
void hudLapCounterSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("DescScale", &DescScale);
	parser.AddValue("MainScale", &MainScale);
}
