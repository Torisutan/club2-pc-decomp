// Four loads of the text widget (for SetBlendColor) come before the shadow color is stored, retail has them after it, as in mcFeHostSelectScreen::Update. 10 variants.
// 0x0043DAE0
void mcFeNetworkLoginScreen::Update()
{
	mcFeNetworkLoginWidgets *items = Items;
	if (IsActive()) {
		Vector4 color, shadowColor;
		LoggingInFade.Update();
		color.Set(LoggingInTextColor);
		color.Scale(LoggingInFade.Value);
		uiRef<mcFeColors> colors = HUB->GetColors();
		color.w *= colors->GetColor(mcFeColors::ListMenuRegular, false).w;
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(LoggingInFade.Value);
		items->LoggingInText->SetBlendColor(color, 0);
		items->LoggingInText->SetShadowColor(shadowColor, 0);
		items->LoggingInText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->LoggingInText->SetScale(TextScale, TextScale);
		LoginSucceededFade.Update();
		color.Set(LoginSucceededTextColor);
		color.Scale(LoginSucceededFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(LoginSucceededFade.Value);
		items->LoginSucceededText->SetBlendColor(color, 0);
		items->LoginSucceededText->SetShadowColor(shadowColor, 0);
		items->LoginSucceededText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->LoginSucceededText->SetScale(TextScale, TextScale);
		LoggedOutFade.Update();
		color.Set(LoggedOutTextColor);
		color.Scale(LoggedOutFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(LoggedOutFade.Value);
		items->LoggedOutText->SetBlendColor(color, 0);
		items->LoggedOutText->SetShadowColor(shadowColor, 0);
		items->LoggedOutText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->LoggedOutText->SetScale(TextScale, TextScale);
		LoginMessageFade.Update();
		color.Set(LoginMessageTextColor);
		color.Scale(LoginMessageFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(LoginMessageFade.Value);
		items->LoginMessageText->SetBlendColor(color, 0);
		items->LoginMessageText->SetShadowColor(shadowColor, 0);
		items->LoginMessageText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->LoginMessageText->SetScale(TextScale, TextScale);
		mcFEHub *hub = HUB;
		uiRef<mcFeMainMenu> menu = static_cast<mcFeMainMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainMenu, "mcFeMainMenu"));
		switch (State) {
			case StateLogOut:
				mcFeInternet::Shutdown();
				mcFeInternet::Deactivate();
				State = StateLoggedOut;
				menu->SelectAfterLogout();
				LoggedOutFade.Show(false);
				mcFEHub::SetUnknown6957AC(false);
				break;
			case StateLogIn:
				if (!LoggingInFade.IsMoving()) {
					mcFeInternet::Activate();
					if (mcFeInternet::Active && !mcFeInternet::Initialized) {
						unsigned int index = HUB->GetUserNames()->GetNameIndex();
						if (index < mcFeInternet::GetNumNames())
							mcFeInternet::InitGuest(index);
						else
							mcFeInternet::Init(PlayerName);
					}
					State = StateLoggingIn;
				}
				break;
			case StateLoggingIn:
				if (mcFeInternet::LoginState != mcFeInternet::LOGIN_BUSY && mcFeInternet::LoginState != mcFeInternet::RESULT_OK) {
					Displayf("Failed to login");
					State = StateFailed;
					items->ErrorBox->SetText("NET_LoginFailed", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					items->ErrorBox->Select(1);
					items->ErrorBox->Show();
					LoggingInFade.Hide(false);
					Input->SetActive(false);
				} else if (mcFeInternet::Initialized) {
					Displayf("Logged in successfully");
					ShowLoggedIn();
				}
				break;
			case StateLoggedOut:
				if (!LoggedOutFade.IsMoving()) {
					State = StateDone;
					hub->Back();
				}
				break;
			case StateLoggedIn:
				if (!LoginSucceededFade.IsMoving()) {
					State = StateDone;
					hub->Back();
				}
				break;
		}
		mcUiGroup::Update();
	}
}
