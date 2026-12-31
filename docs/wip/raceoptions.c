// Functions of src/mcfe/raceoptions.c that are not EXACT yet; they need its includes and definitions.

// HandleEvent: retail inlines uiBase::Get() for the two variables, ours calls it (10 variants). The rest is the same but for the frame, which that makes 4 bytes larger, and the registers of event and hub.
// 0x00434A70
void mcFeRaceOptions::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcUiGroup::HandleEvent(sender, event, data);
	mcFEHub *hub = HUB;
	mcFeRaceOptionsWidgets *items = Items;
	switch (State) {
		case StatePassword:
			{
				if (event == uiInputAccept)
					event = mcUiKeyboardAccepted;
				else if (event == uiInputCancel)
					event = mcUiKeyboardCancelled;
				if (event == mcUiKeyboardAccepted) {
					if (items->Keyboard->GetText()[0]) {
						items->KeyboardInput->SetActive(false);
						items->Keyboard->Hide(false);
						items->PasswordHeading->Hide(false);
						Input->Reset();
						Input->SetActive(true);
						Errorf("mcFeRaceOptions::StandardEventHandler() - must find another way to set password");
						NETMGR->SetPassword(items->Keyboard->GetText());
						hub->GetColors()->SetMessageMode(false, true);
						hub->Open(mcFEHub::ScreenWaitForPlayers);
					}
				} else if (event == mcUiKeyboardCancelled) {
					items->KeyboardInput->SetActive(false);
					items->Keyboard->Hide(false);
					items->PasswordHeading->Hide(false);
					Input->Reset();
					Input->SetActive(true);
					State = StateMenu;
					hub->GetColors()->SetMessageMode(false, true);
				}
			}
			break;
		case StateMenu:
			if (event == uiInputCancel) {
				if (AcceptsInput())
					hub->Back();
			} else if (event == uiInputAccept) {
				if (AcceptsInput()) {
					int selection = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainSelectionVar, "uiVariable"))->GetInteger();
					int networkType = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::NetworkTypeVar, "uiVariable"))->GetInteger();
					if (selection == mcFEHub::SELECTION_NETWORK) {
						if (networkType == mcFEHub::NETWORK_INTERNET && items->EntryType->Variable->GetInteger() == ENTRY_PRIVATE) {
							State = StatePassword;
							items->KeyboardInput->SetActive(true);
							items->Keyboard->Show(false);
							items->Keyboard->SetText("");
							items->Keyboard->ResetCursor();
							items->KeyboardInput->Reset();
							Input->SetActive(false);
							items->PasswordHeading->Show(false);
							hub->GetColors()->SetMessageMode(true, true);
						} else {
							hub->Open(mcFEHub::ScreenWaitForPlayers);
						}
					} else {
						hub->Open(mcFEHub::ScreenGame);
					}
				}
			} else if (event == uiInputExtra2) {
				if (AcceptsInput() && items->FlowControl->CurrentGroup->GetHelpText())
					HUB->GetHelpPopup()->Open(items->FlowControl->CurrentGroup->GetHelpText());
			}
			break;
	}
}
