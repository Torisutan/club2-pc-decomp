// 10 variants: all the same except the tests that bring event to the two cases of the keyboard (19 lines). Not tried: logOut together with an if in place of the switch
// 0x00441140
void mcFeSavegameSelect::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	mcFEHub *hub = HUB;
	mcFeSavegameSelectWidgets *items = Items;
	uiRef<mcFeMemCard> memCard = hub->GetMemCard();
	mcUiGroup::HandleEvent(sender, event, data);
	if (State == StateList || State == StateWaiting) {
		if (event == uiInputCancel) {
			if (AcceptsInput())
				GoBack();
		} else if (event == uiInputAccept) {
			if (AcceptsInput() && items->List->HasCursor()) {
				Selected = items->List->GetCursorKey();
				bool logOut = false;         // another player has another account
				if (Selected >= 0) {
					if (State == StateWaiting)
						memCard->Unknown5C3560();
					State = StateLoad;
					logOut = true;
				} else if (Selected == ItemNewGame) {
					State = StateKeyboard;
					hub->GetColors()->SetMessageMode(true, true);
					items->Keyboard->Show(false);
					items->Keyboard->ResetCursor();
					items->Keyboard->SetText("");
					items->KeyboardInput->SetActive(true);
					items->KeyboardInput->Reset();
					items->KeyboardHeading->Show(false);
					Input->SetActive(false);
					logOut = true;
				} else if (Selected == ItemNoCard) {
					if (State == StateWaiting)
						memCard->Unknown5C3560();
					State = StateWithoutSaving;
					memCard->NewGame();
					memCard->GetCard()->ClearName();
				}
				if (logOut && mcFeInternet::Initialized) {
					mcFeInternet::Shutdown();
					mcFeInternet::Deactivate();
					uiRef<mcFeMainMenu> menu = static_cast<mcFeMainMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainMenu, "mcFeMainMenu"));
					menu->SelectAfterLogout();
					mcFEHub::SetUnknown6957AC(false);
				}
			}
		} else if (event == mcUiListMenuClicked) {
			if (static_cast<uiItemEventData &>(*data).Index == items->List->GetCursorRow())
				HandleEvent(sender, uiInputAccept, data);
		}
	} else if (State == StateKeyboard) {
		if (event == uiInputAccept)
			event = mcUiKeyboardAccepted;
		else if (event == uiInputCancel)
			event = mcUiKeyboardCancelled;
		switch (event) {
		case mcUiKeyboardAccepted:
			if (!Items->Keyboard->GetText()[0])
				break;
			// fall through
		case mcUiKeyboardCancelled:
			items->KeyboardHeading->Hide(false);
			items->Keyboard->Hide(false);
			items->KeyboardInput->SetActive(false);
			Input->SetActive(true);
			Input->Reset();
			hub->GetColors()->SetMessageMode(false, true);
			if (event == mcUiKeyboardAccepted) {
				State = StateCreate;
				memCard->Unknown5C3560();
			} else if (!MEMCARD->Unknown4BB570()) {
				memCard->Unknown5C3560();
				State = StateUpdateList;
			} else {
				State = StateWaiting;
			}
			break;
		}
	}
}
