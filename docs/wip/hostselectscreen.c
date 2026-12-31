// Functions of src/mcfe/hostselectscreen.c that are not EXACT yet; they need its includes and definitions.

static int NatUpdateCount;               // 0x006957C4, for the message about it

// Whether the player has the city of the match and a car for it.
// Two lines of blocks differ: retail keeps the end of the CARS_BIKES case (return true) and jumps back to it from CARS_COPS, we merge the third call of both. 10 variants.
// 0x00435C30
static bool IsMatchUnlocked(int match)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.IsCityOpen(mcFeInternet::GetMatchCity(match), false)) {
		int car;
		switch (mcFeInternet::GetMatchCars(match)) {
			case mcFeInternet::CARS_LA:
				for (car = 0; car <= 9; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_PARIS:
				for (car = 10; car <= 18; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_TOKYO:
				for (car = 19; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_LA_PARIS:
				for (car = 0; car <= 18; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_PARIS_TOKYO:
				for (car = 10; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_LA_PARIS_TOKYO:
				for (car = 0; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_BIKES:
				return progress.IsCarUnlocked(6) || progress.IsCarUnlocked(15) || progress.IsCarUnlocked(24);
			case mcFeInternet::CARS_COPS:
				return progress.IsCarUnlocked(31) || progress.IsCarUnlocked(29) || progress.IsCarUnlocked(30);
			default:
				return true;
		}
	}
	return false;
}

// Exact in a test. It needs IsMatchUnlocked in the same file, which is static and gets match in eax. 1 variant.
// 0x004365E0
void mcFeHostSelectScreen::SelectMatch(int match)
{
	SelectedMatch = -1;
	int networkType = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::NetworkTypeVar, "uiVariable"))->GetInteger();
	if (match >= 0 && match < mcFeInternet::GetNumMatches()) {
		if (!NETMGR->GetNetworkAvailable()) {
			Errorf("Cannot select game because cable disconnected?");
			return;
		}
		if (networkType == mcFEHub::NETWORK_LAN) {
			JoinMatch(match, 0);
			return;
		}
		if (!mcFeInternet::HasMatchSettings(match)) {
			Errorf("Cannot select game because we don't yet know its filter settings");
			return;
		}
		SelectedMatch = match;
		if (SearchByName && !IsMatchUnlocked(match)) {
			State = StateLocked;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_NotUnlockedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			return;
		}
		Items->Keyboard->SetText("");
		int car = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger();
		if (mcFeInternet::IsCarAllowed(mcFeInternet::GetMatchCars(match), car)) {
			State = StateCheckPassword;
		} else {
			BadCarMatch = mcFeInternet::GetMatchID(match);
			State = StateShowBadCar;
		}
	} else
		Errorf("Selected race as it was disappearing - matchIndex=%d", match);
}

// Only the arguments of the Displayf call differ: retail reads the current list index twice, for the key and for the row; the registers after it follow from that. 10 variants.
// 0x004367C0
void mcFeHostSelectScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFeHostSelectWidgets *items = Items;
	bool leave = false;
	switch (State) {
		case StateList:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					leave = true;
				}
			} else if (event == uiInputAccept) {
				if (AcceptsInput() && items->List->HasCursor()) {
					int match = GetSelectedMatch();
					mcFeHostListMenu *list = items->List;
					unsigned __int64 key = list->GetCursorKey();
					Displayf("User selected listIndex %d, matchIndex %d, id is 0x%08X %08X", list->GetCursorRow(), match,
						(unsigned int)(key >> 32), (unsigned int)key);
					SelectMatch(match);
				}
			} else if (event == mcUiListMenuClicked) {
				if (AcceptsInput()) {
					mcFeHostListMenu *list = items->List;
					if (list->HasCursor() && static_cast<uiItemEventData &>(*data).Index == list->GetCursorRow())
						HandleEvent(sender, uiInputAccept, data);
				}
			}
			break;
		case StateBadCar:
			if (event == mcFeMsgBoxClosed) {
				__int64 key = 0;
				if (mcFeInternet::GetNumMatches() > 0)
					key = mcFeInternet::GetMatchID(SelectedMatch);
				if (BadCarMatch == key) {
					switch (static_cast<uiItemEventData &>(*data).Value) {
						case 1:
							{
								int match = SelectedMatch;
								if (match >= 0) {
									Input->SetActive(true);
									Input->Reset();
									State = StateCheckPassword;
									mcFeInternet::ChooseAllowedCar(mcFeInternet::GetMatchCars(match));
								}
							}
							break;
						case 2:
							Input->SetActive(true);
							Input->Reset();
							Items->List->SetInput(Input);
							State = StateList;
							break;
					}
				} else {
					State = StateError;
					NETMGR->Reset();
					Items->ErrorBox->SetText("HS_ConnectionFailedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					Input->SetActive(false);
				}
				BadCarMatch = -1;
			}
			break;
		case StatePassword:
			if (event == mcUiKeyboardAccepted) {
				if (items->Keyboard->GetText()[0]) {
					__int64 key = 0;
					if (mcFeInternet::GetNumMatches() > 0)
						key = mcFeInternet::GetMatchID(GetSelectedMatch());
					if (PasswordMatch == key) {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						HUB->GetColors()->SetMessageMode(false, true);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						State = StateJoin;
					} else {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						HUB->GetColors()->SetMessageMode(false, true);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						State = StateError;
						NETMGR->Reset();
						Items->ErrorBox->SetText("HS_HostLeftMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
						Items->ErrorBox->Select(1);
						Items->ErrorBox->Show();
						Input->SetActive(false);
						PasswordMatch = -1;
					}
				}
			} else if (event == mcUiKeyboardCancelled) {
				items->KeyboardInput->SetActive(false);
				items->Keyboard->Hide(false);
				HUB->GetColors()->SetMessageMode(false, true);
				items->PasswordHeading->Hide(false);
				Input->Reset();
				Input->SetActive(true);
				State = StateList;
			}
			break;
		case StateWrongPassword:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case State5:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateLocked:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateError:
			if (event == mcFeMsgBoxClosed && sender != items->ConnectingBox) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
			}
			break;
		case StateNat:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					mcFEHub *hub = HUB;
					State = StateLeaving;
					mcFeInternet::StopNat();
					NatMatch = -1;
					hub->Back();
				}
			} else if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				mcFeInternet::StopNat();
				NatMatch = -1;
				NETMGR->Quit(QUIT_JOIN_FAILED);
			}
			break;
		case StateJoining:
			if (event == uiInputCancel) {
				if (AcceptsInput()) {
					leave = true;
				}
			} else if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				NETMGR->Quit(QUIT_JOIN_FAILED);
			}
			break;
		case StateSearchFailed:
			if (event == mcFeMsgBoxClosed) {
				Input->SetActive(true);
				Input->Reset();
				Items->List->SetInput(Input);
				State = StateList;
				ConnectingShown = false;
				leave = true;
			}
			break;
	}
	if (leave) {
		mcFEHub *hub = HUB;
		State = StateLeaving;
		hub->Back();
	}
}

// Two loads of the text widget come before the shadow color is stored, not after it, and the end of StateShowBadCar is shared the other way round (retail jumps back to the one of StateJoining). 14 variants.
// 0x00437420
void mcFeHostSelectScreen::Update()
{
	mcFeHostSelectWidgets *items = Items;
	if (IsActive()) {
		Vector4 color, shadowColor;
		SearchingFade.Update();
		color.Set(SearchingColor);
		color.Scale(SearchingFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(SearchingFade.Value);
		items->SearchingText->SetBlendColor(color, 0);
		items->SearchingText->SetShadowColor(shadowColor, 0);
		items->SearchingText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->SearchingText->SetScale(TextScale, TextScale);
		NoGamesFade.Update();
		color.Set(NoGamesColor);
		color.Scale(NoGamesFade.Value);
		shadowColor.Set(TextShadowColor);
		shadowColor.Scale(NoGamesFade.Value);
		items->NoGamesText->SetBlendColor(color, 0);
		items->NoGamesText->SetShadowColor(shadowColor, 0);
		items->NoGamesText->SetShadowOffset(ShadowOffsetX, ShadowOffsetY);
		items->NoGamesText->SetScale(TextScale, TextScale);
		switch (State) {
			case StateList:
				Items->List->Clear(true);
				if (mcFeInternet::SearchState == mcFeInternet::SEARCH_FAILED) {
					State = StateSearchFailed;
					const char *text = "HS_SearchFailedMsgBox";
					if (!NETMGR->GetNetworkAvailable())
						text = "MS_SearchFailedPulledCableMsgBox";
					NETMGR->Reset();
					Items->ErrorBox->SetText(text, "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					SearchingFade.Hide(false);
					NoGamesFade.Hide(false);
					Input->SetActive(false);
				} else {
					int count = 0;
					if (mcFeInternet::GetNumMatches() > 0) {
						for (int i = 0; i < mcFeInternet::GetNumMatches(); i++) {
							if (mcFeInternet::GetMatchMaxPlayers(i)) {
								if (!mcFeInternet::HasMatchSettings(i))
									Warningf("Hiding matchIndex %d because data isn't valid", i);
								else {
									if (mcFeInternet::MatchHasPassword(i))
										AnyPassword = true;
									Items->List->AddMatch(mcFeInternet::GetMatchID(i), mcFeInternet::MatchHasPassword(i),
										mcFeInternet::GetMatchName(i), mcFeInternet::GetMatchCity(i), mcFeInternet::GetMatchType(i),
										mcFeInternet::GetMatchHook(i), mcFeInternet::GetMatchRace(i), mcFeInternet::GetMatchNumPlayers(i),
										mcFeInternet::GetMatchMaxPlayers(i), mcFeInternet::GetMatchPing(i), mcFeInternet::GetMatchCars(i));
									count++;
								}
							}
						}
					}
					if (count > 0) {
						if (VisibleText != TextNone) {
							SearchingFade.Hide(false);
							NoGamesFade.Hide(false);
							VisibleText = TextNone;
						}
					} else if (mcFeInternet::SearchState == mcFeInternet::SEARCH_DONE && VisibleText != TextNoGames) {
						SearchingFade.Hide(false);
						NoGamesFade.Show(false);
						VisibleText = TextNoGames;
					}
				}
				break;
			case StateNat:
				{
					if (NatUpdateCount == 0)
						Displayf("NAT Negotiation mode");
					NatUpdateCount = (NatUpdateCount + 1) % 30;
					mcFEHub *hub = HUB;
					int match = NatMatch;
					netAddress address;
					bool connected = false;
					if (mcFeInternet::UpdateNat(match, &connected, &address)) {
						if (connected) {
							NETMGR->SetPublicIP(mcFeInternet::GetPublicIP());
							NETMGR->SetRanked(true);
							NETMGR->Join(address, PlayerName, 0, 0, 0, 0);
							State = StateJoining;
							Items->List->SetInput(0);
							JoinTime = datTimeManager::GetElapsedTime();
							mcFeInternet::MatchJoined(match);
							hub->Open(mcFEHub::ScreenWaitForPlayers);
							State = StateJoined;
							NatMatch = -1;
						} else {
							Errorf("NAT Negotiation failed");
							if (ConnectingShown) {
								Items->ConnectingBox->Hide();
								Input->SetActive(true);
								ConnectingShown = false;
							}
							State = StateError;
							NETMGR->Reset();
							Items->ErrorBox->SetText("HS_HostUnreachableMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
							Items->ErrorBox->Select(1);
							Items->ErrorBox->Show();
							Input->SetActive(false);
							NatMatch = -1;
						}
					}
				}
				break;
			case StateJoining:
				if (NETMGR->IsActive()) {
					if (ConnectingShown) {
						Items->ConnectingBox->Hide();
						Input->SetActive(true);
						ConnectingShown = false;
					}
					if (SelectedMatch >= 0) {
						mcFeInternet::MatchJoined(SelectedMatch);
						HUB->Open(mcFEHub::ScreenWaitForPlayers);
						State = StateJoined;
					}
				} else if (!ConnectingShown && datTimeManager::GetElapsedTime() - JoinTime > 0.5f) {
					Items->ConnectingBox->SetText("HS_Connecting", "IO_Cancel", 1, 0, 0, 0, 0, 0, 0);
					Items->ConnectingBox->Select(1);
					Items->ConnectingBox->Show();
					Input->SetActive(false);
					ConnectingShown = true;
				} else if (datTimeManager::GetElapsedTime() - JoinTime > 8.0f) {
					Items->ConnectingBox->Hide();
					ConnectingShown = false;
					State = StateError;
					Warningf("Waiting for join request acknowledgement, timed out after 8 seconds!");
					NETMGR->Reset();
					Items->ErrorBox->SetText("HS_ConnectionFailedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
					Items->ErrorBox->Select(1);
					Items->ErrorBox->Show();
					Input->SetActive(false);
				}
				break;
			case StateJoined:
				if (NETMGR->IsActive()) {
					if (ConnectingShown) {
						Items->ConnectingBox->Hide();
						Input->SetActive(true);
						ConnectingShown = false;
					}
				}
				break;
			case StateJoin:
				if (SelectedMatch >= 0)
					JoinMatch(SelectedMatch, Items->Keyboard->GetText());
				break;
			case StateShowBadCar:
				State = StateBadCar;
				Items->ErrorBox->SetText("HS_BadCarMsgBox", "IO_OK", 1, "IO_Cancel", 2, 0, 0, 0, 0);
				Items->ErrorBox->Select(1);
				Items->ErrorBox->Show();
				Input->SetActive(false);
				break;
			case StateCheckPassword:
				{
					int match = SelectedMatch;
					if (match >= 0) {
						if (!mcFeInternet::MatchHasPassword(match))
							State = StateJoin;
						else {
							PasswordMatch = mcFeInternet::GetMatchID(match);
							State = StatePassword;
							HUB->GetColors()->SetMessageMode(true, true);
							items->KeyboardInput->SetActive(true);
							items->Keyboard->Show(false);
							items->Keyboard->ResetCursor();
							items->KeyboardInput->Reset();
							items->PasswordHeading->Show(false);
							Input->SetActive(false);
						}
					}
				}
				break;
		}
		UpdatePerimeter();
		mcUiGroup::Update();
	}
}
