// Functions of src/mcfe/perimeter.c that are not EXACT yet; they need its includes and definitions.

// Update: one push of the arguments of SetTopPosition stands one instruction too early (push edx / fstp st(0)). 9 variants.
// 0x00438B60
void mcFePerimeter::Update()
{
	if (IsActive()) {
		float time = datTimeManager::GetElapsedTime();
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::Perimeter, false));
			SetBarColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterBars, false));
			SetGlowColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterGlow, false));
			SetButtonColor(static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::PerimeterButtonTexts, false));
		}

		float startX = PositionXEnd - Timings[CurrentTransition].PositionTimingX;
		float progress = Max(0.0f, Min(1.0f, (time - startX) / (PositionXEnd - startX)));
		progress = EaseInOut(progress);
		Current.TopPosX = Lerp(progress, Last.TopPosX, Layouts[CurrentLayout].TopPosX * RenderScale);
		Current.BottomPosX = Lerp(progress, Last.BottomPosX, Layouts[CurrentLayout].BottomPosX * RenderScale);
		float startY = PositionYEnd - Timings[CurrentTransition].PositionTimingY;
		progress = Max(0.0f, Min(1.0f, (time - startY) / (PositionYEnd - startY)));
		progress = EaseInOut(progress);
		Current.TopPosY = Lerp(progress, Last.TopPosY, Layouts[CurrentLayout].TopPosY);
		Current.BottomPosY = Lerp(progress, Last.BottomPosY, Layouts[CurrentLayout].BottomPosY);
		SetTopPosition(Current.TopPosX, Current.TopPosY);
		SetBottomPosition(Current.BottomPosX, Current.BottomPosY);

		if (!StopSoundPlayed && (time > startX || time > startY)) {
			StopSound->Stop();
			StopSound->Play();
			StopSoundPlayed = true;
		}

		int i;
		if (time > ButtonPosSwitchTime && !ButtonsSwitched) {
			for (i = 0; i < ButtonCount; i++)
				Buttons[i]->UseNewText();
			ShowButtons();
			ButtonsCleared = false;
			ButtonsSwitched = true;
		}
		for (i = 0; i < ButtonCount; i++) {
			if (time > ButtonPosSwitchTime)
				Current.Text[i] = Layouts[CurrentLayout].Text[i];
			else
				Current.Text[i] = Last.Text[i];
			SetButtonPosition(i, Current.Text[i].XPos, Current.Text[i].YPos, Current.Text[i].RightAligned);
		}

		if (Timings[CurrentTransition].TopBarAlphaTiming > 0.0f) {
			float start = TopBarAlphaEnd - Timings[CurrentTransition].TopBarAlphaTiming;
			progress = Max(0.0f, Min(1.0f, (time - start) / (TopBarAlphaEnd - start)));
			progress = EaseInOut(progress);
		} else {
			progress = 1.0f;
		}
		Current.TopBarAlpha = Lerp(progress, Last.TopBarAlpha, Layouts[CurrentLayout].TopBarAlpha);
		SetTopBarOpacity(Current.TopBarAlpha);
		if (Timings[CurrentTransition].BottomBarAlphaTiming > 0.0f) {
			float start = BottomBarAlphaEnd - Timings[CurrentTransition].BottomBarAlphaTiming;
			progress = Max(0.0f, Min(1.0f, (time - start) / (BottomBarAlphaEnd - start)));
			progress = EaseInOut(progress);
		} else {
			progress = 1.0f;
		}
		Current.BottomBarAlpha = Lerp(progress, Last.BottomBarAlpha, Layouts[CurrentLayout].BottomBarAlpha);
		SetBottomBarOpacity(Current.BottomBarAlpha);
	}
	mcUiPerimeter::Update();
}
