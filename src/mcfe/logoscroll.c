// The file name is ours.
#include "mcfe/logoscroll.h"
#include "mcfe/names.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "ui/base.h"
#include "ui/string.h"
#include "vector/mathutil.h"

// 0x0043B5C0
void mcFeLogoScroll::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	for (int i = 0; i < LayerCount; i++) {
		char prefix[64];
		formatf(prefix, sizeof(prefix), "logoScroll.layer[%i]", i);
		Layers[i].FileIO(parser, prefix);
	}
}

// 0x0043B620
mcFeLogoScroll::Logo::Logo()
{
	Texture = 0;
	State = StateFree;
}

// 0x0043B630
mcFeLogoScroll::Layer::Layer() : LastBirth(0.0f)
{
	NewLogo = -1;
	Count = 0;
	MaxCount = 20;
	RespawnTime = 1.0f;
	Opacity = 0.5f;
	OpacityVar = 0.0f;
	Color = mcFeColors::CentralMenuRestOfText;
	ColorVar = 0.0f;
	SpeedX = 30.0f;
	SpeedY = 10.0f;
	SpeedXVar = 10.0f;
	SpeedYVar = 2.0f;
	SpeedSizeRelationship = false;
	Scale = 1.0f;
	ScaleVar = 0.0f;
	Life = 0.0f;
	LifeVar = 2.0f;
	FadeInDelay = 1.0f;
	FadeInSpeed = 0.5f;
	FadeOutSpeed = 1.0f;
	ParticleBorder = 10;
	BirthBox.Visible = false;
	BirthBox.X = 0;
	BirthBox.Y = 0;
	BirthBox.W = 510;
	BirthBox.H = 220;
	LifeBox.Visible = false;
	LifeBox.X = 0;
	LifeBox.Y = 0;
	LifeBox.W = 510;
	LifeBox.H = 220;
}

// 0x0043B750
void mcFeLogoScroll::Layer::FileIO(datParser &parser, const char *prefix)
{
	char key[128];
	formatf(key, sizeof(key), "%s.mMaxCount", prefix);
	parser.AddValue(key, &MaxCount);
	formatf(key, sizeof(key), "%s.mRespawnTime", prefix);
	parser.AddValue(key, &RespawnTime);
	formatf(key, sizeof(key), "%s.mOpacity", prefix);
	parser.AddValue(key, &Opacity);
	formatf(key, sizeof(key), "%s.mOpacityVar", prefix);
	parser.AddValue(key, &OpacityVar);
	formatf(key, sizeof(key), "%s.mColor", prefix);
	parser.AddValue(key, &Color);
	formatf(key, sizeof(key), "%s.mColorVar", prefix);
	parser.AddValue(key, &ColorVar);
	formatf(key, sizeof(key), "%s.mSpeedX", prefix);
	parser.AddValue(key, &SpeedX);
	formatf(key, sizeof(key), "%s.mSpeedY", prefix);
	parser.AddValue(key, &SpeedY);
	formatf(key, sizeof(key), "%s.mSpeedXVar", prefix);
	parser.AddValue(key, &SpeedXVar);
	formatf(key, sizeof(key), "%s.mSpeedYVar", prefix);
	parser.AddValue(key, &SpeedYVar);
	formatf(key, sizeof(key), "%s.mSpeedSizeRelationship", prefix);
	parser.AddValue(key, &SpeedSizeRelationship);
	formatf(key, sizeof(key), "%s.mScale", prefix);
	parser.AddValue(key, &Scale);
	formatf(key, sizeof(key), "%s.mScaleVar", prefix);
	parser.AddValue(key, &ScaleVar);
	formatf(key, sizeof(key), "%s.mLife", prefix);
	parser.AddValue(key, &Life);
	formatf(key, sizeof(key), "%s.mLifeVar", prefix);
	parser.AddValue(key, &LifeVar);
	formatf(key, sizeof(key), "%s.mFadeInDelay", prefix);
	parser.AddValue(key, &FadeInDelay);
	formatf(key, sizeof(key), "%s.mFadeInSpeed", prefix);
	parser.AddValue(key, &FadeInSpeed);
	formatf(key, sizeof(key), "%s.mFadeOutSpeed", prefix);
	parser.AddValue(key, &FadeOutSpeed);
	formatf(key, sizeof(key), "%s.mParticleBorder", prefix);
	parser.AddValue(key, &ParticleBorder);
	formatf(key, sizeof(key), "%s.mLifeBoxX", prefix);
	parser.AddValue(key, &LifeBox.X);
	formatf(key, sizeof(key), "%s.mLifeBoxY", prefix);
	parser.AddValue(key, &LifeBox.Y);
	formatf(key, sizeof(key), "%s.mLifeBoxW", prefix);
	parser.AddValue(key, &LifeBox.W);
	formatf(key, sizeof(key), "%s.mLifeBoxH", prefix);
	parser.AddValue(key, &LifeBox.H);
	formatf(key, sizeof(key), "%s.mBirthBoxX", prefix);
	parser.AddValue(key, &BirthBox.X);
	formatf(key, sizeof(key), "%s.mBirthBoxY", prefix);
	parser.AddValue(key, &BirthBox.Y);
	formatf(key, sizeof(key), "%s.mBirthBoxW", prefix);
	parser.AddValue(key, &BirthBox.W);
	formatf(key, sizeof(key), "%s.mBirthBoxH", prefix);
	parser.AddValue(key, &BirthBox.H);
}

// 0x0043BCA0
mcFeLogoScroll::~mcFeLogoScroll()
{
}

// 0x0043BD70
void mcFeLogoScroll::Draw()
{
	if (Opacity != 0.0f) {
		for (int i = 0; i < LayerCount; i++) {
			Layer &layer = Layers[i];
			if (layer.LifeBox.Visible) {
				gfxRenderState::SetTexture(0);
				gfxDrawRect(layer.LifeBox.X, layer.LifeBox.Y, layer.LifeBox.X + layer.LifeBox.W, layer.LifeBox.Y + layer.LifeBox.H, 0, 0, 1, 1,
					PackColor(0.0f, 1.0f, 1.0f, 0.1f), 0, 0, 0.0f);
			}
			if (layer.BirthBox.Visible) {
				gfxRenderState::SetTexture(0);
				gfxDrawRect(layer.BirthBox.X, layer.BirthBox.Y, layer.BirthBox.X + layer.BirthBox.W, layer.BirthBox.Y + layer.BirthBox.H, 0, 0, 1, 1,
					PackColor(0.0f, 1.0f, 1.0f, 0.1f), 0, 0, 0.0f);
			}
			for (int j = 0; j < MaxLogos; j++) {
				Logo &logo = layer.Logos[j];
				if (logo.State != StateFree && logo.Visibility > 0.0f) {
					Vector4 color = Colors->GetColor(layer.Color, false);
					color.x += logo.ColorVar.x;
					color.y += logo.ColorVar.y;
					color.z += logo.ColorVar.z;
					float opacity = Opacity < logo.Visibility ? Opacity : logo.Visibility;
					color.w = color.w * (opacity * (logo.ColorVar.w + layer.Opacity));
					gfxRenderState::SetTexture(logo.Texture);
					gfxDrawRect((int)logo.Position.x, (int)logo.Position.y, (int)(logo.GetRight()), (int)(logo.GetBottom()),
						0, logo.Texture->Height, logo.Texture->Width, 0, PackColor(color), 0, 0, 0.0f);
				}
			}
		}
	}
}

// 0x0043BFC0
mcFeLogoScroll::mcFeLogoScroll(const char *name, int priority) : uiVisual(name, 0, 0, 0), Random(1)
{
	AddToMaster(priority);
	SetTuned(true);
	SetFileFromMaster(true);
	Colors = static_cast<mcFeColors *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Colors, "mcFeColors"));
	Opacity = 0.0f;
}
