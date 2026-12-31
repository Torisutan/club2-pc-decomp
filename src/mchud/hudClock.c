// The file name is ours.
#include "mchud/hudClock.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/stringtable.h"

// 0x004A40F0
void mcHudClock::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "timer");
	char file[100];
	formatf(file, sizeof(file), "timer_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	Time = 0.0f;
	SetReady(true);
}

// 0x004A41A0
void mcHudClock::Reset()
{
	if (!Visible)
		SetVisible(true);
	Time = 0.0f;
}

// 0x004A41C0
void mcHudClock::SetFormat()
{
	Format.SetBox(0, 50, 0, 250);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A41F0
mcHudClockShared::mcHudClockShared() : RegularColor(0.0f, 0.7f, 0.4f, 0.8f)
{
	LoadOnce("clock");
}

// 0x004A4250
void mcHudClockShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
}

// 0x004A4280
mcHudClockSharedNumViewports::mcHudClockSharedNumViewports()
{
	MainScale = 1.0f;
}

// 0x004A42B0
mcHudClock::mcHudClock()
{
	Font = 0;
	Race = 0;
	SetFormat();
}

// 0x004A4370
mcHudClock::~mcHudClock()
{
	txtFreeFontTex(Font);
}

// 0x004A4830
void mcHudClockSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("MainScale", &MainScale);
}
