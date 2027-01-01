// Parts of src/mchud/splash.c that are not exact yet. They were tested at their places in that file, with these headers added:
// gfx/viewport.h, mcgame/player.h, mcgame/playermgr.h, mchud/hudTimer.h, vector/mathutil.h.

#include "gfx/viewport.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mchud/hudTimer.h"
#include "vector/mathutil.h"

// hudSplashFade::Update: only the x87 stack differs. Retail stores `time` and loads it again (ours keeps it on the stack), and ends both uses of Lerp
// with fadd, fxch, fstp where ours has faddp. Ranges as inline methods, other temporaries and `? :` changed neither.
// Round 7: about 25 variants; 11 lines differ.
// 0x0049CCE0
void hudSplashFade::Update()
{
	hudSplashAnim::Update();
	if (StartOffset + Length <= Time) {
		Splash->SetActive(false);
		return;
	}
	hudSplash *splash = Splash;
	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	float time = Time - StartOffset;
	if (time > 0.6f && !SoundPlayed) {
		splash->PlaySound(false);
		SoundPlayed = true;
	}

	float alpha, scale;
	if (time >= 0.0f) {
		if (time <= FadeIn.AnimLength)
			alpha = FadeIn.Get(time);
		else {
			float start = Length - FadeOut.AnimLength;
			if (time > start)
				alpha = Lerp((time - start) / FadeOut.AnimLength, FadeOut.StartValue, FadeOut.EndValue);
			else
				alpha = FadeIn.EndValue;
		}
		if (time <= ScaleIn.AnimLength)
			scale = ScaleIn.Get(time);
		else {
			float start = Length - ScaleOut.AnimLength;
			if (time > start)
				scale = Lerp((time - start) / ScaleOut.AnimLength, ScaleOut.StartValue, ScaleOut.EndValue);
			else
				scale = ScaleIn.EndValue;
		}
	} else {
		alpha = 0.0f;
		scale = 1.0f;
	}
	Splash->SetBlendColor(Vector4(splash->BlendColor.x, splash->BlendColor.y, splash->BlendColor.z, alpha));
	Splash->SetScale(scale);
	if (CurrentRace.NumPlayers > 1 && !CurrentRace.Unknown159 && Height < 0.272f)
		Height = 0.272f;
	Splash->SetPosition(window.X + window.Width * 0.5f, window.Y + window.Height * Height);
}

// hudSplashMoveToTimer::Update: 85 lines, 203 of 204 instructions. The offsets added in the calls of Lerp (round 8) give the stack slots of retail.
// What is left: eax, ecx and edx are turned by one place from the first load after the early return on (splash->Player: eax in retail, ecx here),
// and retail loads destY before it adds. 9 variants: order of the declarations, x and y without middleX and middleY, operands, locals for the sums.
// 0x0049D040
void hudSplashMoveToTimer::Update()
{
	hudSplashAnim::Update();
	if (Time >= Length) {
		Splash->SetActive(false);
		return;
	}
	hudSplash *splash = Splash;
	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	mcHudTimer *timer = GetPlayer(splash->Player)->GetHud()->GetTimer();

	float alpha, scale;
	if (Time <= FadeIn.AnimLength)
		alpha = FadeIn.Get(Time);
	else {
		float start = Length - FadeOut.AnimLength;
		if (start < Time)
			alpha = Lerp((Time - start) / FadeOut.AnimLength, FadeOut.StartValue, FadeOut.EndValue);
		else
			alpha = FadeIn.EndValue;
	}
	if (Time <= ScaleIn.AnimLength)
		scale = ScaleIn.Get(Time);
	else {
		float start = Length - ScaleOut.AnimLength;
		if (start < Time)
			scale = Lerp((Time - start) / ScaleOut.AnimLength, ScaleOut.StartValue, ScaleOut.EndValue);
		else
			scale = ScaleIn.EndValue;
	}

	float x, y;
	float middleX = window.X + window.Width * 0.5f;
	float middleY = window.Y + window.Height * 0.3f;
	float start = Length - MoveLength;
	if (start < Time) {
		float t = (Time - start) / MoveLength;
		int destX, destY;
		timer->GetPosition(destX, destY);
		if (SoundsPlayed == 1) {
			Splash->PlaySound(true);
			SoundsPlayed = 2;
		}
		x = Lerp(t, middleX, destX + DestOffsetX);
		y = Lerp(t, middleY, destY + DestOffsetY);
	} else {
		x = middleX;
		y = middleY;
	}
	Splash->SetBlendColor(Vector4(splash->BlendColor.x, splash->BlendColor.y, splash->BlendColor.z, alpha));
	Splash->SetScale(scale);
	Splash->SetPosition(x, y);
	if (FadeIn.AnimLength * 0.5f >= Time && SoundsPlayed == 0) {
		Splash->PlaySound(false);
		SoundsPlayed = 1;
	}
}
