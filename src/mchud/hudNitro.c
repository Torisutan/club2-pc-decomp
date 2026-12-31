// The file name is ours.
#include "mchud/hudNitro.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/texture.h"
#include "snd_control/control.h"

// 0x0049FFD0
void hudNitro::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "nitro");
	char file[100];
	formatf(file, sizeof(file), "nitro_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Texture = gfxGetTexture("hud_turbo_nitrobars", 0, false);
	if (Texture)
		SetReady(true);
}

// 0x004A0390
hudNitroShared::TexData::TexData()
{
	Width = 12;
	Height = 40;
	BackgroundX = 0;
	BackgroundY = 0;
	BarX = 0;
	BarY = 0;
	BarBottom = 0;
	BarHeight = 128;
}

// 0x004A03C0
void hudNitroShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Width", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Background_X", name);
	parser.AddValue(value, &BackgroundX);
	formatf(value, sizeof(value), "%s.Segment_Background_Y", name);
	parser.AddValue(value, &BackgroundY);
	formatf(value, sizeof(value), "%s.Segment_NitrBar_X", name);
	parser.AddValue(value, &BarX);
	formatf(value, sizeof(value), "%s.Segment_NitroBar_Y", name);
	parser.AddValue(value, &BarY);
	formatf(value, sizeof(value), "%s.BarActualHeightInPixels", name);
	parser.AddValue(value, &BarHeight);
	formatf(value, sizeof(value), "%s.BarOffsetFromBottom", name);
	parser.AddValue(value, &BarBottom);
}

// 0x004A0590
hudNitro::~hudNitro()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	delete Sound;
}

// 0x004A0620
hudNitroShared::hudNitroShared()
{
	LoadOnce("nitro");
}

// 0x004A0670
void hudNitroShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	SinglePlayer.FileIO(parser, "SinglePlayer");
	MultiPlayer.FileIO(parser, "MultiPlayer");
}

// 0x004A06A0
hudNitro::hudNitro()
{
	Texture = 0;
	Sound = 0;
	Unknown40 = 0;
	if (NumViews == 1)
		Tex = &Shared->SinglePlayer;
	else
		Tex = &Shared->MultiPlayer;
	LastMax = -1;
	LastCount = -1;
}

// 0x004A54A0
void hudNitro::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x004A0560
hudNitroSharedNumViewports::hudNitroSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudNitroSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

