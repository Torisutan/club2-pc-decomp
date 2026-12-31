// The file name is ours.
#include "mchud/hudFlag.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/carpickups.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"

// 0x0049EBC0
void hudFlag::Init(int player, hudHud *hud, int anchor)
{
	hudElement::Init(player, hud, anchor, "flag");
	Pickups = GetPlayer(player)->GetCar()->Pickups;
	Texture = gfxGetTexture("hud_tac_suplumental", 0, false);
	if (Texture) {
		Segment = &Shared->Detonator;
		if (RACEMGR->Race) {
			if (RACEMGR->Race->Type == 10)
				Segment = &Shared->Flag;
			else
				Segment = &Shared->Detonator;
		}
		SetReady(true);
	}
}

// 0x0049EE30
void hudFlag::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
	parser.AddValue("ScreenScale", &ScreenScale);
}

// 0x0049EE60
hudFlagShared::Segment::Segment()
{
	Width = 64;
	Height = 64;
	X = 0;
	Y = 0;
}

// 0x0049EE80
void hudFlagShared::Segment::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Width", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_X", name);
	parser.AddValue(value, &X);
	formatf(value, sizeof(value), "%s.Segment_Y", name);
	parser.AddValue(value, &Y);
}

// 0x0049EF60
hudFlag::~hudFlag()
{
	if (Texture)
		gfxReleaseTexture(Texture);
}

// 0x0049EFC0
hudFlagShared::hudFlagShared() : RegularColor(1.0f, 1.0f, 1.0f, 1.0f), RedColor(0.8f, 0.1f, 0.1f, 1.0f), BlueColor(0.1f, 0.1f, 0.8f, 1.0f)
{
	LoadOnce("flag");
}

// 0x0049F050
void hudFlagShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("RegularColor", &RegularColor);
	parser.AddValue("RedColor", &RedColor);
	parser.AddValue("BlueColor", &BlueColor);
	Flag.FileIO(parser, "FlagTexData");
	Detonator.FileIO(parser, "DetonatorTexData");
}

// 0x0049F0D0
hudFlag::hudFlag()
{
	Pickups = 0;
	ScreenScale = 1.0f;
	Opacity = 0.0f;
}
