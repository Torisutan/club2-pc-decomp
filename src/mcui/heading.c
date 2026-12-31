// The file name is ours. Draw (0x0044F9A0) is in docs/wip/mcui_heading.c.
#include "mcui/heading.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "text/fonttex.h"
#include "ui/master.h"
#include "ui/string.h"

// 0x0044F980
mcUiHeading::~mcUiHeading()
{
	txtFreeFontTex(Font);
}

// 0x0044FDD0
void mcUiHeading::SetTextColor(const Vector4 &color)
{
	TextColor = color;
}

// 0x0044FDF0
void mcUiHeading::SetShadowColor(const Vector4 &color)
{
	ShadowColor = color;
}

// 0x0044FE10
void mcUiHeading::Show(bool atOnce)
{
	if (Anim == ANIM_NONE) {
		AnimStart = datTimeManager::GetElapsedTime();
		if (InitialSlideFromLeft) {
			Anim = ANIM_ENTER_FROM_LEFT;
			if (atOnce)
				AnimStart -= InitialLeftSlideAnimLength;
		} else {
			Anim = ANIM_ENTER_FROM_RIGHT;
			if (atOnce)
				AnimStart -= InitialRightSlideAnimLength;
		}
		SetVisible(true);
	}
}

// 0x0044FE90
void mcUiHeading::Hide(bool atOnce)
{
	if (Anim == ANIM_NONE) {
		AnimStart = datTimeManager::GetElapsedTime();
		if (ExitSlideToLeft) {
			Anim = ANIM_EXIT_TO_LEFT;
			if (atOnce)
				AnimStart -= ExitRightSlideAnimLength;
		} else {
			Anim = ANIM_EXIT_TO_RIGHT;
			if (atOnce)
				AnimStart -= ExitLeftSlideAnimLength;
		}
		SetVisible(true);
	}
}

// 0x0044FF10
bool mcUiHeading::IsMoving()
{
	return Anim == ANIM_ENTER_FROM_RIGHT || Anim == ANIM_ENTER_FROM_LEFT || Anim == ANIM_EXIT_TO_RIGHT || Anim == ANIM_EXIT_TO_LEFT;
}

// 0x0044FF40
void mcUiHeading::FileIO(datParser &parser)
{
	uiVisual::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[160];
	formatf(name, sizeof(name), "%sTextColor", prefix);
	parser.AddValue(name, &TextColor);
	formatf(name, sizeof(name), "%sShadowColor", prefix);
	parser.AddValue(name, &ShadowColor);
	formatf(name, sizeof(name), "%smMotionBlurIterations", prefix);
	parser.AddValue(name, &MotionBlurIterations);
	formatf(name, sizeof(name), "%smMotionBlurTimeOffset", prefix);
	parser.AddValue(name, &MotionBlurTimeOffset);
	formatf(name, sizeof(name), "%smMotionBlurFadeOff", prefix);
	parser.AddValue(name, &MotionBlurFadeOff);
	formatf(name, sizeof(name), "%sInitialLeftSlideAnimLength", prefix);
	parser.AddValue(name, &InitialLeftSlideAnimLength);
	formatf(name, sizeof(name), "%sInitialRightSlideAnimLength", prefix);
	parser.AddValue(name, &InitialRightSlideAnimLength);
	formatf(name, sizeof(name), "%sInitalSlideFromLeft", prefix);
	parser.AddValue(name, &InitialSlideFromLeft);
	formatf(name, sizeof(name), "%sExitLeftSlideAnimLength", prefix);
	parser.AddValue(name, &ExitLeftSlideAnimLength);
	formatf(name, sizeof(name), "%sExitRightSlideAnimLength", prefix);
	parser.AddValue(name, &ExitRightSlideAnimLength);
	formatf(name, sizeof(name), "%sExitSlideToLeft", prefix);
	parser.AddValue(name, &ExitSlideToLeft);
	formatf(name, sizeof(name), "%sFontScalingXY", prefix);
	parser.AddValue(name, &FontScalingXY);
	formatf(name, sizeof(name), "%sShadowXOffset", prefix);
	parser.AddValue(name, &ShadowXOffset);
	formatf(name, sizeof(name), "%sShadowYOffset", prefix);
	parser.AddValue(name, &ShadowYOffset);
}

// 0x00450290
mcUiHeading::mcUiHeading(const char *name, const char *text, int priority) : uiVisual(name, 30, 85, 0)
{
	ShadowXOffset = -4.0f;
	ShadowYOffset = -5.0f;
	FontScalingXY = 1.0f;
	TextColor.Set(0.75f, 0.41f, 0.22f, 1.0f);
	ShadowColor.Set(0.0f, 0.0f, 0.0f, 0.22f);
	AnimStart = 0.0f;
	Anim = ANIM_NONE;
	MotionBlurIterations = 5;
	MotionBlurTimeOffset = 7.0f;
	MotionBlurFadeOff = 0.66f;
	LeftX = -640.0f;
	RightX = 1280.0f;
	InitialLeftSlideAnimLength = 1.0f;
	InitialRightSlideAnimLength = 0.8f;
	ExitLeftSlideAnimLength = 0.8f;
	ExitRightSlideAnimLength = 1.0f;
	Font = 0;
	InitialSlideFromLeft = false;
	ExitSlideToLeft = true;
	Identifier = text;
	Text = 0;
	SetFileFromMaster(true);
	AddToMaster(priority);
	Font = txtGetFontTex("navigator_largest", false);
	Font->SetHalfPixel(true);
}
