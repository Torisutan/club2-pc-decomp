// The file name is ours.
#include "mchud/hudRankDisplay.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racer.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

// 0x004A3A70
void hudRankDisplay::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "rank_display");
	char file[100];
	formatf(file, sizeof(file), "rank_display_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Race = RACEMGR->Race;
	Font = txtGetFontTex("crystalclear", false);
	Font->SetHalfPixel(true);
	NumRacers = -1;
	SetReady(true);
}

// 0x004A3B20
void hudRankDisplay::Reset()
{
	NumRacers = -1;
}

// 0x004A3B30
void hudRankDisplay::SetFormat()
{
	Format.SetBox(0, 200, 0, 140);
	Format.SetAlign(txtFormat::RIGHT);
	Format.SetFixedWidth(false);
}

// 0x004A3B60
void hudRankDisplay::PositionChanged()
{
	SetFormat();
}

// 0x004A3B70
hudRankDisplayShared::hudRankDisplayShared() : RegularColor(0.5f, 0.5f, 0.5f, 0.8f), HighlightColor(0.3f, 0.3f, 0.3f, 0.8f)
{
	LoadOnce("rankdisplay");
}

// 0x004A3BE0
void hudRankDisplayShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("HighlightColor", &HighlightColor);
}

// 0x004A3C20
hudRankDisplaySharedNumViewports::hudRankDisplaySharedNumViewports()
{
	DescScale = 0.5f;
	MainScale = 1.0f;
}

// 0x004A3C50
void hudRankDisplaySharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("DescScale", &DescScale);
	parser.AddValue("MainScale", &MainScale);
}

// 0x004A3C90
hudRankDisplay::hudRankDisplay()
{
	Font = 0;
	Race = 0;
	SetFormat();
}

// 0x004A3D50
hudRankDisplay::~hudRankDisplay()
{
	txtFreeFontTex(Font);
}
