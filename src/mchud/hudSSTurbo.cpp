#include "mchud/hudSSTurbo.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/texture.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "snd_control/control.h"

// 0x004A0790
void hudSSTurbo::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "slipstreamturbo");
	char file[100];
	formatf(file, sizeof(file), "slipstreamturbo_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Texture = gfxGetTexture("hud_turbo_nitrobars", 0, false);
	if (Texture) {
#line 65
		MeterSound = NEW sndControl("HUD:sst_meter");
		MeterSound->SetGroup(AUDIOMGR->HudGroup);
		FullSound = NEW sndControl("HUD:sst_full");
		FullSound->SetGroup(AUDIOMGR->HudGroup);
		LastTurbo = 0.0f;
		SetReady(true);
	}
}

// 0x004A0D10
hudSSTurboShared::TexData::TexData()
{
	Width = 128;
	Height = 128;
	BackgroundX = 0;
	BackgroundY = 0;
	BarX = 0;
	BarY = 0;
	BarBottom = 0;
	BarHeight = 128;
}

// 0x004A0D40
void hudSSTurboShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Witdth", name);
	parser.AddValue(value, &Width);
	formatf(value, sizeof(value), "%s.Segment_Height", name);
	parser.AddValue(value, &Height);
	formatf(value, sizeof(value), "%s.Segment_Background_X", name);
	parser.AddValue(value, &BackgroundX);
	formatf(value, sizeof(value), "%s.Segment_Background_Y", name);
	parser.AddValue(value, &BackgroundY);
	formatf(value, sizeof(value), "%s.Segment_TurboBar_X", name);
	parser.AddValue(value, &BarX);
	formatf(value, sizeof(value), "%s.Segment_TurboBar_Y", name);
	parser.AddValue(value, &BarY);
	formatf(value, sizeof(value), "%s.BarActualHeightInPixels", name);
	parser.AddValue(value, &BarHeight);
	formatf(value, sizeof(value), "%s.BarOffsetFromBottom", name);
	parser.AddValue(value, &BarBottom);
}

// 0x004A0F10
hudSSTurbo::~hudSSTurbo()
{
	if (Texture)
		gfxReleaseTexture(Texture);
	delete MeterSound;
	delete FullSound;
}

// 0x004A0FA0
hudSSTurboShared::hudSSTurboShared()
	: RegularTurboColor(1.0f, 1.0f, 1.0f, 0.2f), HighlightTurboColor(1.0f, 1.0f, 1.0f, 1.0f),
	RegularBurnoutColor(1.0f, 0.0f, 0.0f, 0.2f), HighlightBurnoutColor(1.0f, 0.0f, 0.0f, 1.0f),
	LowerHighlightThreshold(0.0f), UpperHighlightThreshold(1.0f)
{
	LoadOnce("slipstreamturbo");
}

// 0x004A1040
void hudSSTurboShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("LowerHighlightThreshold", &LowerHighlightThreshold);
	parser.AddValue("UpperHighlightThreshold", &UpperHighlightThreshold);
	parser.AddValue("RegularTurboColor", &RegularTurboColor);
	parser.AddValue("HighlightTurboColor", &HighlightTurboColor);
	parser.AddValue("RegularBurnoutColor", &RegularBurnoutColor);
	parser.AddValue("HighlightBurnoutColor", &HighlightBurnoutColor);
	SinglePlayer.FileIO(parser, "SinglePlayer");
	MultiPlayer.FileIO(parser, "MultiPlayer");
}

// 0x004A1150
hudSSTurbo::hudSSTurbo()
{
	Texture = 0;
	MeterSound = 0;
	FullSound = 0;
	BlinkAngle = 0.0f;
	if (NumViews == 1)
		Tex = &Shared->SinglePlayer;
	else
		Tex = &Shared->MultiPlayer;
}

// 0x004A54A0
void hudSSTurbo::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x004A0EE0
hudSSTurboSharedNumViewports::hudSSTurboSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudSSTurboSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}

