// Functions of src/mcfe/mainmenu.c that are not exact yet.
// HandleEvent also needs mcfe/networkwaitforplayersscreen.h and mcfe/hostselectscreen.h.
#include "mcfe/mainmenu.h"

// Not exact: the same instructions, but eax, ecx and edx take turns in another order. 10 variants.
// 0x00429AA0
void mcFeMainMenu::UpdateLocks()
{
	int i;
	mcFeMainMenuWidgets *items = Items;
	mcUnlocking *progress = &PROGRESSMGR->Progress;
	int count = items->City->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->City->GetItem(i).Option;
		option->Disabled = !progress->IsCityOpen(option->Value, false);
	}
	count = items->Cars->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->Cars->GetItem(i).Option;
		datRef<mcUiFlowControl::SelectionOption> option1 = items->Player1Cars->GetItem(i).Option;
		datRef<mcUiFlowControl::SelectionOption> option2 = items->Player2Cars->GetItem(i).Option;
		option->Disabled = !progress->IsCarUnlocked(option->Value);
		option1->Disabled = !progress->IsCarUnlocked(option1->Value);
		option2->Disabled = !progress->IsCarUnlocked(option2->Value);
	}
	count = items->CareerCars->GetCount();
	for (i = 0; i < count; i++) {
		datRef<mcUiFlowControl::SelectionOption> option = items->CareerCars->GetItem(i).Option;
		option->Disabled = !progress->IsCarUnlocked(option->Value);
	}
	UpdateRaceLocks();
	items->FlowControl->Reset();
}

// Not exact: the exe spills items after its use for CareerCars and has the format strings and new options in ebx. 9 variants.
// 0x004291A0
void mcFeMainMenu::AddVehicle(int car, const char *name, const char *icon, bool disabled)
{
	USES_UNICODE;
	mcFeMainMenuWidgets *items = Items;
	datRef<mcUiFlowControl::SelectionOption> option;
	const char *helpText = 0;
	char help[100];
	wchar_t text[80];
	formatf(help, sizeof(help), "%s_Help", name);
	if (STRINGTABLE.Exists(help))
		helpText = help;
	const wchar_t *vehicle = STRINGTABLE.Get(name)->Text;
	const wchar_t *prefix = STRINGTABLE.Get("CM_VehiclePrefix")->Text;
	swprintf(text, L"%s%s", prefix, vehicle);
	option = items->Cars->AddOption(text, icon, -1, 0, -1, 0).Option;
	option->SetValue(car);
	option->Disabled = disabled;
	option->SetPicture(car);
	option->SetHelpTextFromStringtable(helpText);
	if (IsCareerCar(car)) {
		option = items->CareerCars->AddOption(text, icon, -1, 0, -1, 0).Option;
		option->SetValue(car);
		option->Disabled = disabled;
		option->SetPicture(car);
		option->SetHelpTextFromStringtable(helpText);
	}
	const wchar_t *format = UNICODE_COPY("%s%s");
	vehicle = STRINGTABLE.Get(name)->Text;
	prefix = STRINGTABLE.Get("CM_VehiclePrefix_player_1")->Text;
	swprintf(text, format, prefix, vehicle);
#line 3869
	option = NEW mcUiFlowControl::SelectionOption(0);
	option->SetValue(car);
	option->SetText(text, true);
	option->SetIcon(icon);
	option->Disabled = disabled;
	option->SetPicture(car);
	option->SetHelpTextFromStringtable(helpText);
	items->Player1Cars->AddOption(option, 0);
	format = UNICODE_COPY("%s%s");
	vehicle = STRINGTABLE.Get(name)->Text;
	prefix = STRINGTABLE.Get("CM_VehiclePrefix_player_2")->Text;
	swprintf(text, format, prefix, vehicle);
#line 3882
	option = NEW mcUiFlowControl::SelectionOption(0);
	option->SetValue(car);
	option->SetText(text, true);
	option->SetIcon(icon);
	option->Disabled = disabled;
	option->SetPicture(car);
	option->SetHelpTextFromStringtable(helpText);
	items->Player2Cars->AddOption(option, 0);
}

// Not exact: only the register and the stack slot of hub differ. The exe loads it into eax and still has it there at the first GetPerimeter;
// ours takes ecx, and the slot of city. 10 variants. mcFeRaceOptions::Reset (0x00435210) hides the virtual uiGroup::Reset (+0x94), but
// the exe calls it directly, so its real name is another one.
// 0x0042AC50
void mcFeMainMenu::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFeMainMenuWidgets *items = Items;
	mcFEHub *hub = HUB;

	if (State == StateMissingDevice) {
		if (event == mcFeMsgBoxClosed) {
			Input->SetActive(true);
			Input->Reset();
			State = StateNormal;
		}
		return;
	}

	if (!(sender == Input || sender == hub->GetPerimeter())) {
		if (sender == items->Keyboard) {
			if (event == mcUiKeyboardAccepted) {
				if (items->Keyboard->GetText()[0]) {
					uiRef<uiVariable> hostName = FindVariable(mcFeNames::FilterHostNameVar);
					hostName->SetString(items->Keyboard->GetText());
					items->KeyboardInput->SetActive(false);
					items->Keyboard->Hide(false);
					items->KeyboardHeading->Hide(false);
					Input->Reset();
					Input->SetActive(true);
					State = StateNormal;
					hub->GetColors()->SetMessageMode(false, true);
					hub->GetHostSelect()->SearchByName = true;
					hub->Open(mcFEHub::ScreenHostSelect);
				}
			} else if (event == mcUiKeyboardCancelled) {
				items->KeyboardInput->SetActive(false);
				items->Keyboard->Hide(false);
				items->KeyboardHeading->Hide(false);
				Input->Reset();
				Input->SetActive(true);
				hub->GetColors()->SetMessageMode(false, true);
				State = StateNormal;
			}
		} else if (event == uiVariableIntegerSet) {
			if (sender == uiBase::Get()->Find(mcFeNames::Player1Paint, "uiVariable"))
				StorePaint(0);
			else if (sender == uiBase::Get()->Find(mcFeNames::VehicleColorPlayer2Var, "uiVariable"))
				StorePaint(1);
		} else {
			Call(items->Navigator, &uiWidget::HandleEvent, sender, event, data);
		}
	} else if (event == uiInputAccept) {
		if (AcceptsInput()) {
			if (State == StateHostName && sender == HUB->GetPerimeter()) {
				HandleEvent(items->Keyboard, mcUiKeyboardAccepted, 0);
			} else if (IsSelectionEnabled()) {
				uiRef<uiVariable> city = FindVariable(mcFeNames::CityVar);
				int selection = FindVariable(mcFeNames::MainSelectionVar)->GetInteger();
				if (selection == mcFEHub::SELECTION_CAREER || selection == mcFEHub::SELECTION_ARCADE || selection == mcFEHub::SELECTION_NETWORK ||
					selection == mcFEHub::SELECTION_RACE_EDITOR) {
					int numPlayers = selection == mcFEHub::SELECTION_ARCADE ? FindVariable(mcFeNames::NumberOfPlayersVar)->GetInteger() : 1;
					int pad = hub->FindFreePad(numPlayers);
					if (pad >= 0) {
						char text[100];
						formatf(text, sizeof(text), "MM_ControllerMissing_%d", pad + 1);
						items->MissingDeviceMsgBox->SetText(text, "IO_OK", 1, 0, 0, 0, 0, 0, 0);
						items->MissingDeviceMsgBox->Select(1);
						items->MissingDeviceMsgBox->Show();
						Input->SetActive(false);
						State = StateMissingDevice;
						return;
					}
				}
				if (selection == mcFEHub::SELECTION_CAREER) {
					hub->Open(mcFEHub::ScreenGame);
				} else if (selection == mcFEHub::SELECTION_ARCADE) {
					bool customized = FindVariable(mcFeNames::IsRaceCustomizedVar)->GetInteger() == 1;
					if (customized) {
						hub->GetRaceOptions()->ResetSettings();
						hub->Open(mcFEHub::ScreenRaceOptions);
					} else {
						hub->Open(mcFEHub::ScreenGame);
					}
				} else if (selection == mcFEHub::SELECTION_RACE_EDITOR) {
					if (city->GetInteger() < mcFeMainMenuWidgets::NumEditorCities)
						hub->Open(mcFEHub::ScreenGame);
				} else if (selection == SELECTION_OPTIONS) {
					if (State == StateNormal) {
						int option = items->Options->GetSelectedItem().Option->Picture;
						if (MEMCARD->HasName() && MEMCARD->NeedsSave()) {
							switch (option) {
							case OPTIONS_CREDITS:
								State = StateSaveAndCredits;
								break;
							case OPTIONS_LANGUAGE:
								State = StateSaveAndLanguage;
								break;
							case OPTIONS_CHEATS:
								State = StateSaveAndCheats;
								break;
							case OPTIONS_CONTROLS:
								State = StateSaveAndControllerConfig;
								break;
							case OPTIONS_VIDEO:
								SetResolution(items->Resolution->GetSelectedValue());
								break;
							}
							if (State != StateNormal)
								HUB->GetMemCard()->Save(true);
						} else {
							int screen = mcFEHub::ScreenNone;
							switch (option) {
							case OPTIONS_CREDITS:
								screen = mcFEHub::ScreenGameCredits;
								break;
							case OPTIONS_LANGUAGE:
								screen = mcFEHub::ScreenLanguageSelect;
								break;
							case OPTIONS_CHEATS:
								screen = mcFEHub::ScreenCheatCodes;
								break;
							case OPTIONS_CONTROLS:
								screen = mcFEHub::ScreenControllerConfig;
								break;
							case OPTIONS_VIDEO:
								SetResolution(items->Resolution->GetSelectedValue());
								break;
							}
							if (screen != mcFEHub::ScreenNone) {
								PCOptions.SaveChanges();
								HUB->Open(screen);
							}
						}
					}
				} else if (selection == mcFEHub::SELECTION_NETWORK) {
					uiRef<uiVariable> type = FindVariable(mcFeNames::NetworkTypeVar);
					uiRef<uiVariable> lanRole = FindVariable(mcFeNames::LANRoleVar);
					uiRef<uiVariable> internetRole = FindVariable(mcFeNames::InternetRoleVar);
					bool customized = FindVariable(mcFeNames::IsRaceCustomizedVar)->GetInteger() == 1;
					switch (type->GetInteger()) {
					case mcFEHub::NETWORK_INTERNET:
						switch (internetRole->GetInteger()) {
						case INTERNET_LOGIN:
							hub->Open(mcFEHub::ScreenUserNames);
							break;
						case INTERNET_LOGOUT:
							hub->Open(mcFEHub::ScreenNetworkLogin);
							break;
						case INTERNET_HOST:
							if (type->GetInteger() == mcFEHub::NETWORK_INTERNET) {
								if (mcFeInternet::Initialized) {
									if (customized) {
										hub->GetRaceOptions()->ResetSettings();
										hub->Open(mcFEHub::ScreenRaceOptions);
									} else {
										hub->Open(mcFEHub::ScreenWaitForPlayers);
									}
								} else {
									Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
								}
							}
							break;
						case INTERNET_JOIN:
							if (mcFeInternet::Initialized) {
								uiRef<uiVariable> hostName = FindVariable(mcFeNames::FilterHostNameVar);
								hostName->SetString("");
								hub->GetHostSelect()->SearchByName = false;
								if (items->SearchFilter->GetSelectedItem().Option->Picture == 0)
									hub->Open(mcFEHub::ScreenHostSelect);
								else
									hub->Open(mcFEHub::ScreenNetCustomSettings);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						case INTERNET_JOIN_BY_NAME:
							if (mcFeInternet::Initialized) {
								State = StateHostName;
								items->KeyboardInput->SetActive(true);
								items->Keyboard->Show(false);
								items->Keyboard->SetText("");
								items->Keyboard->ResetCursor();
								items->KeyboardInput->Reset();
								Input->SetActive(false);
								hub->GetColors()->SetMessageMode(true, true);
								items->KeyboardHeading->Show(false);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						case INTERNET_QUICK_MATCH:
							if (mcFeInternet::Initialized) {
								if (items->SearchFilter->GetSelectedItem().Option->Picture == 0)
									hub->Open(mcFEHub::ScreenQuickMatch);
								else
									hub->Open(mcFEHub::ScreenNetCustomSettings);
							} else {
								Errorf("mcFeMainMenu::StandardEventHandler(): the user isn't logged in! They can't access this menu item yet.");
							}
							break;
						default:
							Errorf("bad state - eNetworkTypeInternet");
							break;
						}
						break;
					case mcFEHub::NETWORK_LAN:
						switch (lanRole->GetInteger()) {
						case LAN_HOST:
							if (customized) {
								hub->GetRaceOptions()->ResetSettings();
								hub->Open(mcFEHub::ScreenRaceOptions);
							} else {
								hub->Open(mcFEHub::ScreenWaitForPlayers);
							}
							break;
						case LAN_JOIN:
							hub->Open(mcFEHub::ScreenWaitForPlayers);
							break;
						default:
							Errorf("bad state - eNetworkTypeLAN");
							break;
						}
						break;
					}
				}
			}
		}
	} else if (event == uiInputCancel) {
		if (AcceptsInput()) {
			if (State == StateHostName && sender == HUB->GetPerimeter()) {
				HandleEvent(items->Keyboard, mcUiKeyboardCancelled, 0);
			} else if (State == StateNormal || State == StateControllerConfig) {
				mcMemCard *memCard = MEMCARD;
				PCOptions.SaveChanges();
				if (memCard->HasName() && memCard->NeedsSave()) {
					HUB->GetMemCard()->Save(true);
					State = StateSaveAndBack;
				} else {
					hub->Back();
				}
			}
		}
	} else if (event == uiInputExtra1) {
		if (AcceptsInput() && items->Vehicles && items->Vehicles->IsCurrentLoaded() && items->Vehicles->GetColorCount() > 1) {
			datRef<Group> group = items->FlowControl->CurrentGroup;
			int car = group->GetSelectedItem().Option->Picture;
			if (group == items->Cars || group == items->Player1Cars || group == items->CareerCars) {
				Paints[car] = items->Vehicles->SetColor(Paints[car] + 1);
				FindVariable(mcFeNames::Player1Paint)->SetInteger(Paints[car]);
			} else if (group == items->Player2Cars) {
				Player2Paints[car] = items->Vehicles->SetColor(Player2Paints[car] + 1);
				FindVariable(mcFeNames::VehicleColorPlayer2Var)->SetInteger(Player2Paints[car]);
			}
			ColorSound->Stop();
			ColorSound->Play();
		}
	} else if (event == uiInputExtra2) {
		if (AcceptsInput() && items->FlowControl->CurrentGroup->GetHelpText())
			HUB->GetHelpPopup()->Open(items->FlowControl->CurrentGroup->GetHelpText());
	}
}
