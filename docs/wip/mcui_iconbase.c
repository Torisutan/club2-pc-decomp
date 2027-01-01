// Not exact. DrawIcons: the same code, but in the case STATE_ENTER retail keeps isDone in bl and lastIsOut on the stack, here it is the other
// way round, and the end of that case is merged at another place. With the last test once, after the switch, isDone is in bl, but then edi is
// saved at the start of the function. About 15 versions. The rest of the file is in src/mcui/iconbase.c.
#include "mcui/iconbase.h"
#include "data/timemgr.h"
#include "ui/master.h"
#include "vector/mathutil.h"

// DrawIcons: 5 lines differ (20 before), all at one place: the exe has if (Alpha == 1.0f) isDone = true; but with that the compiler puts lastIsOut in bl
// and isDone on the stack, and then it does not merge the ends of the two cases. With one more value given to isDone the registers and everything else
// are right, so the original had one more that makes no code. Also tried: default, the flags inside the cases or with a value at the top (5 and 3 lines,
// but the stores are before the switch), the last test behind the switch, its order, nested ifs. About 24 variants.
// 0x0045A420
void mcUiIconBase::DrawIcons(DisplayType *lastType, DisplayType *type)
{
	float time = datTimeManager::GetElapsedTime();
	bool lastIsOut, isDone;
	switch (State) {
	case STATE_IDLE:
		if (Current >= 0)
			RenderIcon(Current, Alpha, true);
		break;
	case STATE_ENTER:
		lastIsOut = true;
		isDone = false;
		if (Last >= 0) {
			if (lastType->FadeOutDuration > 0.0f)
				LastAlpha = 1.0f - Min(1.0f, Max(time - LastFadeStart, 0.0f) / lastType->FadeOutDuration);
			else
				LastAlpha = 0.0f;
			if (LastAlpha != 0.0f) {
				RenderIcon(Last, LastAlpha, false);
				lastIsOut = false;
			}
		} else {
			LastAlpha = 0.0f;
		}
		Alpha = 0.0f;
		if (Current >= 0) {
			if (SelectTime + type->LoadDelay < time) {
				if (!FadesIn && IsLoaded(Current, true) && SelectTime + type->FadeInDelay < time) {
					FadeInStart = time;
					FadesIn = true;
					PlayIconSound();
				}
				if (FadesIn) {
					if (type->FadeInDuration > 0.0f)
						Alpha = Min(1.0f, Max(time - FadeInStart, 0.0f) / type->FadeInDuration);
					else
						Alpha = 1.0f;
					RenderIcon(Current, Alpha, true);
					isDone = Alpha == 1.0f;
				}
			}
		} else {
			isDone = true;
		}
		if (lastIsOut && isDone)
			State = STATE_IDLE;
		break;
	case STATE_EXIT:
		lastIsOut = true;
		isDone = true;
		if (Last >= 0) {
			if (lastType->ExitFadeOutDuration > 0.0f)
				LastAlpha = 1.0f - Min(1.0f, Max(time - LastFadeStart, 0.0f) / lastType->ExitFadeOutDuration);
			else
				LastAlpha = 0.0f;
			if (LastAlpha != 0.0f) {
				RenderIcon(Last, LastAlpha, false);
				lastIsOut = false;
			}
		} else {
			LastAlpha = 0.0f;
		}
		if (Current >= 0 && type->ExitFadeOutDuration > 0.0f) {
			float alpha = 1.0f - Min(1.0f, Max(time - ExitFadeStart, 0.0f) / type->ExitFadeOutDuration);
			if (alpha != 0.0f) {
				RenderIcon(Current, alpha, true);
				isDone = false;
			}
		}
		if (lastIsOut && isDone)
			State = STATE_IDLE;
		break;
	}
}
