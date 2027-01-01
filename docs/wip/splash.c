// Parts of src/mchud/splash.c that are not exact yet. They were tested at their places in that file.

// hudSplashFade::Update: only the x87 stack differs. Retail stores `time` and loads it again (ours keeps it on the stack), and ends both uses of Lerp
// with fadd, fxch, fstp where ours has faddp. Ranges as inline methods, other temporaries and `? :` changed neither.
// Round 7: about 25 variants; 11 lines differ.
// Round 10: time set in two steps 11 lines, FadeOut.StartValue between the fades 13. Limit reached.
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
