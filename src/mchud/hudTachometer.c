// The file name is ours.
#include "mchud/hudTachometer.h"
#include "core/output.h"
#include "data/parser.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcgame/playermgr.h"
#include "vehicle/engine.h"
#include "vehicle/sim.h"

// 0x0049F5D0
void hudTachometer::Init(int player, hudHud *hud, int anchor)
{
	int views = NumViews;
	if (views == 3)
		views = 4;
	hudElement::Init(player, hud, anchor, "tachometer");
	char file[100];
	formatf(file, sizeof(file), "tachometer_views_%d", views);
	SharedNumViewports->LoadOnce(file);
	Engine = GetPlayer(player)->GetCar()->Sim->Engine;
	float maxRpm = Engine->MaxRPM;
	Texture = gfxGetTexture("hud_tac_suplumental", false, false);
	if (Texture) {
		const char *name;
		if (maxRpm <= 7000.0f)
			name = "hud_tac_1";
		else if (maxRpm <= 9000.0f)
			name = "hud_tac_2";
		else if (maxRpm <= 10000.0f)
			name = "hud_tac_3";
		else
			name = "hud_tac_4";
		Dial = gfxGetTexture(name, false, false);
		if (Dial) {
			Viewport = gfxPipeline::CreateViewport();
			Viewport->SetScreenOrtho();
			SetReady(true);
		}
	}
}

// 0x0049F700
hudTachometerShared::TexData::TexData()
{
	NeedleWidth = 64;
	NeedleHeight = 64;
	NeedleX = 0;
	NeedleY = 0;
	NeedleCenterX = 0;
	NeedleCenterY = 0;
}

// 0x0049F720
void hudTachometerShared::TexData::FileIO(datParser &parser, const char *name)
{
	char value[160];
	formatf(value, sizeof(value), "%s.Segment_Needle_Witdth", name);
	parser.AddValue(value, &NeedleWidth);
	formatf(value, sizeof(value), "%s.Segment_Needle_Height", name);
	parser.AddValue(value, &NeedleHeight);
	formatf(value, sizeof(value), "%s.Segment_Needle_X", name);
	parser.AddValue(value, &NeedleX);
	formatf(value, sizeof(value), "%s.Segment_Needle_Y", name);
	parser.AddValue(value, &NeedleY);
	formatf(value, sizeof(value), "%s.Needle_Center_Of_Rotation_X", name);
	parser.AddValue(value, &NeedleCenterX);
	formatf(value, sizeof(value), "%s.Needle_Center_Of_Rotation_Y", name);
	parser.AddValue(value, &NeedleCenterY);
}

// 0x0049F880
hudTachometer::~hudTachometer()
{
	if (Dial)
		gfxReleaseTexture(Dial);
	if (Texture)
		gfxReleaseTexture(Texture);
	if (Viewport)
		Viewport->Release();
}

// 0x0049FE40
hudTachometerShared::hudTachometerShared()
{
	CenterX = 0;
	CenterY = 0;
	ZeroRpmAngle = 0.0f;
	MaxRpmAngle = 180.0f;
	LoadOnce("tachometer");
}

// 0x0049FE90
void hudTachometerShared::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Tach_Center_X", &CenterX);
	parser.AddValue("Tach_Center_Y", &CenterY);
	parser.AddValue("ZeroRpmAngle", &ZeroRpmAngle);
	parser.AddValue("MaxRpmAngle", &MaxRpmAngle);
	Tex.FileIO(parser, "TexData");
}

// 0x0049FF10
hudTachometer::hudTachometer()
{
	Viewport = 0;
	Dial = 0;
	Texture = 0;
}

// 0x004A54A0
void hudTachometer::FileIO(datParser &parser)
{
	hudElement::FileIO(parser);
}

// 0x0049F860
hudTachometerSharedNumViewports::hudTachometerSharedNumViewports()
{
	Scaling = 1.0f;
}

// 0x004A5660
void hudTachometerSharedNumViewports::FileIO(datParser &parser)
{
	hudShared::FileIO(parser);
	parser.AddValue("Scaling", &Scaling);
}
