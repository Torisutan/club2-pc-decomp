// The file name is ours.
#include "mchud/hudGear.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/texture.h"
#include "mcgame/playermgr.h"
#include "text/fonttex.h"
#include "vehicle/engine.h"
#include "vehicle/sim.h"
#include "vehicle/transmission.h"

// 0x004A1D70
void hudGear::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "gear");
	char file[100];
	formatf(file, sizeof(file), "gear_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Engine = GetPlayer(player)->GetCar()->Sim->Engine;
	Font = txtGetFontTex("criminal", false);
	if (Font) {
		Font->SetHalfPixel(true);
		Texture = gfxGetTexture("hud_tac_suplumental", 0, false);
		if (Texture)
			SetReady(true);
	}
}

// 0x004A2020
hudGearShared::TexData::TexData()
{
	RedLineWidth = 32;
	RedLineHeight = 32;
	RedLineX = 0;
	RedLineY = 0;
}

// 0x004A2040
void hudGearShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_RedLineWidth", name);
	parser.AddValue(value, &RedLineWidth);
	formatf(value, sizeof(value), "%s.Segment_RedLineHeight", name);
	parser.AddValue(value, &RedLineHeight);
	formatf(value, sizeof(value), "%s.Segment_RedLine_X", name);
	parser.AddValue(value, &RedLineX);
	formatf(value, sizeof(value), "%s.Segment_RedLine_Y", name);
	parser.AddValue(value, &RedLineY);
}

// 0x004A2150
hudGear::~hudGear()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	txtFreeFontTex(Font);
}

// 0x004A21E0
hudGearShared::hudGearShared()
	: TextOffsetX(6), TextOffsetY(0), RegularColor(1.0f, 1.0f, 1.0f, 1.0f), InvertedColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	LoadOnce("gear");
}

// 0x004A2260
void hudGearShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("TextOffsetX", &TextOffsetX);
	parser.AddValue("TextOffsetY", &TextOffsetY);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("InvertedColor", &InvertedColor);
	Tex.FileIO(parser, "TexData");
}

// 0x004A22E0
hudGear::hudGear()
{
	Font = 0;
	Texture = 0;
	Gear = 1;
}

// 0x004A2120
hudGearSharedNumViewports::hudGearSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudGearSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

