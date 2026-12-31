// Not exact, 2 instructions are swapped: for the y of the shadow after the slide the exe does fadd before it makes room for the arguments
// (sub esp, 8), here it is the other way round. The rest of the file is in src/mcui/heading.c.
#include "mcui/heading.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "text/drawbuffer.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

// 0x0044F9A0
void mcUiHeading::Draw()
{
	if (IsActive() && IsVisible()) {
		const wchar_t *text = 0;
		if (Identifier)
			text = STRINGTABLE.Get(Identifier)->GetText();
		else if (Text)
			text = Text;
		if (text) {
			if (Anim == ANIM_NONE) {
				txtFormat format;
				format.SetScale(FontScalingXY, FontScalingXY);
				format.Color = PackColor(ShadowColor);
				Font->Draw(X + ShadowXOffset, Y + ShadowYOffset, text, &format, false, 0);
				format.SetPosition(0, 0);
				format.Color = PackColor(TextColor);
				Font->Draw(X, Y, text, &format, false, 0);
				return;
			}
			float time = datTimeManager::GetElapsedTime();
			float alpha = 1.0f;
			txtDrawBuffer buffer;
			float from, to, length;
			switch (Anim) {
			case ANIM_ENTER_FROM_RIGHT:
				length = InitialLeftSlideAnimLength;
				to = X;
				from = RightX;
				break;
			case ANIM_ENTER_FROM_LEFT:
				length = InitialRightSlideAnimLength;
				from = LeftX;
				to = X;
				break;
			case ANIM_EXIT_TO_RIGHT:
				length = ExitLeftSlideAnimLength;
				to = RightX;
				from = X;
				break;
			case ANIM_EXIT_TO_LEFT:
				length = ExitRightSlideAnimLength;
				from = X;
				to = LeftX;
				break;
			default:
				Quitf("mcUiHeading::DoRendering(): unhandled anim type: %d", Anim);
				return;
			}
			Font->Draw(0.0f, 0.0f, text, FontScalingXY, FontScalingXY, 0, false, &buffer);
			for (int i = 0; i < MotionBlurIterations; i++) {
				float blurTime = Max(time - (i + 1) * MotionBlurTimeOffset * 0.001f, AnimStart);
				alpha *= MotionBlurFadeOff;
				Vector4 color;
				color.Set(TextColor.x, TextColor.y, TextColor.z, alpha);
				float progress = (blurTime - AnimStart) / length;
				float t = Min(1.0f, Max(0.0f, progress));
				buffer.Draw(EaseInOut(t) * (to - from) + from, Y, PackColor(color));
			}
			float progress = (time - AnimStart) / length;
			float t = Min(1.0f, Max(0.0f, progress));
			float x = EaseInOut(t) * (to - from) + from;
			buffer.Draw(x + ShadowXOffset, Y + ShadowYOffset, PackColor(ShadowColor));
			buffer.Draw(x, Y, PackColor(TextColor));
			if (AnimStart + length < time) {
				if (Anim == ANIM_EXIT_TO_RIGHT || Anim == ANIM_EXIT_TO_LEFT)
					SetVisible(false);
				Anim = ANIM_NONE;
			}
		}
	}
}
