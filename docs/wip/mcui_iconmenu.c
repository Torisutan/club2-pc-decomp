// Not exact, but close. The rest of the file is in src/mcui/iconmenu.c.
#include "mcui/iconmenu.h"
#include "mcui/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "input/mouse.h"
#include "snd_control/control.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <algorithm>
#include <math.h>

inline int Lerp(float t, int a, int b)
{
	return (int)(a + (b - a) * t);
}

// Two instructions are swapped at the end: the exe drops the last float before it stores Extra. The same as Blend in centralmenu.c.
// 0x00463670
void mcUiIconMenu::Blend(const Icon *from, const Icon *to, Icon *result, float t)
{
	result->Index = to->Index;
	result->Texture = to->Texture;
	result->Rgba.Lerp(t, Colors[from->Color], Colors[to->Color]);
	result->Color = to->Color;
	result->Depth = Lerp(t, from->Depth, to->Depth);
	result->PosX = Lerp(t, from->PosX, to->PosX);
	result->PosY = Lerp(t, from->PosY, to->PosY);
	result->ScaleX = Lerp(t, from->ScaleX, to->ScaleX);
	result->ScaleY = Lerp(t, from->ScaleY, to->ScaleY);
	result->Extra = to->Extra;
}

// The operands of one sum are swapped: the exe loads SlideOutShrinkPartLength before AnimStart for shrinkEnd. The order in the source does not
// change it.
// 0x004656C0
void mcUiIconMenu::Draw()
{
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		switch (Anim) {
		case ANIM_CHANGE:
			if (AnimStart + ChangeLength > time) {
				float t = (time - AnimStart) / ChangeLength;
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				LastAnim = ANIM_CHANGE;
				Anim = ANIM_NONE;
			}
			break;
		case ANIM_NEW_GROUP: {
			float half = UpDownAnimLength * 0.5f;
			if (half + AnimStart > time) {
				float t = EaseInOut((time - AnimStart) / half);
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else if (AnimStart + UpDownAnimLength > time) {
				float t = EaseInOut(Max(0.0f, (time - AnimStart - half) / half));
				Blend(Corner, Current, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				LastAnim = ANIM_NEW_GROUP;
				Anim = ANIM_NONE;
			}
			break;
		}
		case ANIM_ENTER:
			if (!(AnimStart + SlideInInitialPauseLength > time)) {
				float slideLength = SlideInSlidePartLength + SlideInInitialPauseLength;
				float slideEnd = slideLength + AnimStart;
				if (slideEnd > time) {
					if (!FlyInSoundPlayed) {
						FlyInSound->Stop();
						FlyInSound->Play();
						FlyInSoundPlayed = true;
					}
					float t = EaseOut((time - (AnimStart + SlideInInitialPauseLength)) / SlideInSlidePartLength);
					Blend(From, To, Blended, t);
					DrawLayout(Blended, 1.0f, true);
				} else if (SlideInAnimLength + AnimStart > time) {
					Blend(To, Current, Blended, (time - slideEnd) / (SlideInAnimLength - slideLength));
					DrawLayout(Blended, 1.0f, true);
				} else {
					LastAnim = ANIM_ENTER;
					Anim = ANIM_NONE;
				}
			}
			break;
		case ANIM_EXIT: {
			float shrinkEnd = SlideOutShrinkPartLength + AnimStart;
			if (shrinkEnd > time) {
				if (!OffScreenSoundPlayed) {
					OffScreenSound->Stop();
					OffScreenSound->Play();
					OffScreenSoundPlayed = true;
				}
				float t = EaseIn((time - AnimStart) / SlideOutShrinkPartLength);
				Blend(From, To, Blended, t);
				DrawLayout(Blended, 1.0f, true);
			} else {
				float cornerLength = SlideOutToSecondCornerPartLength + SlideOutShrinkPartLength;
				float cornerEnd = cornerLength + AnimStart;
				if (cornerEnd > time) {
					Blend(To, Corner, Blended, (time - shrinkEnd) / SlideOutToSecondCornerPartLength);
					DrawLayout(Blended, 1.0f, true);
				} else if (SlideOutAnimLength + AnimStart > time) {
					Blend(Corner, Current, Blended, (time - cornerEnd) / (SlideOutAnimLength - cornerLength));
					DrawLayout(Blended, 1.0f, true);
				} else {
					LastAnim = ANIM_EXIT;
					Anim = ANIM_NONE;
				}
			}
			break;
		}
		case ANIM_NONE:
			LastAnim = ANIM_NONE;
			break;
		}
		if (Anim == ANIM_NONE) {
			UpdateColors(Current);
			DrawLayout(Current, 1.0f, true);
		}
		AnimOvertime = 0.0f;
	}
}
