// Functions of src/mcfe/networkwaitforplayersscreen.c that are not exact yet.
#include "mcfe/networkwaitforplayersscreen.h"
#include "core/output.h"
#include "mcgame/netmgr.h"

// One instruction differs, in the second loop: the exe has test edx, edi for IsValid, here it is test edi, edx. 10 variants tried.
// Takes the team from the last players of a team that has too many for the new number of players.
// Round 7: 3 more variants without effect.
// 0x004217E0
void mcFeNetworkWaitForPlayersScreen::RemoveExtraTeamMembers(bool onlyPresent)
{
	int teams = NextRace.Teams;
	int red = 0;
	int blue = 0;
	int count = onlyPresent ? NETMGR->GetPeerCount() : NextRace.NumPlayers;
	int half = (count + 1) / 2;
	int i;
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i)) {
			switch (NextRace.Players[i].Team) {
				case 0:
					break;
				case 1:
					red++;
					break;
				case 2:
					blue++;
					break;
				default:
					Quitf("mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers(): Unsupported team color");
					break;
			}
		}
	}
	for (i = NextRace.NumPlayers - 1; i >= 0; i--) {
		if (NETMGR->IsValid(i)) {
			if (NextRace.Players[i].Team == 1) {
				if ((teams == 2 && red > half) || (teams == 3 && red >= count)) {
					red--;
					NextRace.Players[i].Team = 0;
				}
			} else if (NextRace.Players[i].Team == 2) {
				if ((teams == 2 && blue > half) || (teams == 3 && blue >= count)) {
					blue--;
					NextRace.Players[i].Team = 0;
				}
			}
		}
	}
}

// 2 lines differ, and the order of the source is a stopgap: the exe sets acceptText once, behind the test of the cursor row, and has that row in ebp,
// the register of acceptText. Written like this (the text in both branches) our compiler does the same but sets ebp before the jump. With the assignment
// once behind the if, teamText gets ebp and acceptText a place on the stack (37 lines). About 30 variants.
// 0x004243E0
void mcFeNetworkWaitForPlayersScreen::UpdatePerimeter()
{
	mcFeNetworkWaitForPlayersWidgets *items = Items;
	mcUiPerimeter *perimeter = static_cast<mcUiPerimeter *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Perimeter, "mcUiPerimeter"));
	const char *cancelText = "";
	const char *bootText = "";
	const char *teamText = "";
	const char *acceptText = "";
	const char *chatText = "";
	const char *statusText = "";
	if (HUB->GetCurrentScreen() != mcFEHub::ScreenWaitForPlayers || HUB->Changing || !(AcceptsInput() || State == StateClosingChatKeyboard))
		return;
	switch (State) {
		case StateWaiting:
			if (CountdownStart == 0) {
				int teams = NextRace.Teams;
				if (NETMGR->GetMyIndex() == 0) {
					if (!NETMGR->GetNetworkAvailable())
						statusText = "net_cable_disconnected";
					else if (NETMGR->IsNatDone())
						statusText = "BT_NAT_Ready";
					else
						statusText = "BT_NAT_Waiting";
				}
				if (NETMGR->GetMyIndex() == 0) {
					if (items->Players->GetCursorRow() > 0) {
						bootText = "BT_boot_player";
						acceptText = "BT_ok_to_start_the_game";
					} else {
						acceptText = "BT_ok_to_start_the_game";
					}
				}
				if (!HostLost)
					chatText = "BT_to_show_chat_keyboard";
				if ((NextRace.RaceType == mcRaceConfig::TYPE_CTF || NextRace.RaceType == mcRaceConfig::TYPE_DETONATE) && (teams == 3 || teams == 2)) {
					if (items->Players->GetCursorRow() == NETMGR->GetMyIndex())
						teamText = "BT_change_team_membership";
				}
			}
			// fall through
		case StateSearching:
		case StateJoining:
			cancelText = "BT_back_to_previous_screen";
			break;
		case StateChatKeyboard:
			cancelText = "BT_back_to_cancel_input";
			acceptText = "BT_ok_to_press_key";
			teamText = "BT_for_hot_keys";
			chatText = items->ChatKeyboard->IsInSavedTexts() ? "BT_to_toggle_hotkey_pages" : "BT_to_shift";
			break;
	}
	if (!NETMGR->GetNetworkAvailable())
		teamText = "net_cable_disconnected";
	perimeter->SetButton(mcUiPerimeter::ButtonAccept, acceptText, true, this, uiInputAccept, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::ButtonCancel, cancelText, true, this, uiInputCancel, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button2, teamText, true, this, uiInputExtra1, &uiWidget::ReceiveEvent);
	if (State == StateChatKeyboard)
		perimeter->SetButton(mcUiPerimeter::Button5, chatText, true, this, uiInputSelect, &uiWidget::ReceiveEvent);
	else
		perimeter->SetButton(mcUiPerimeter::Button5, chatText, true, this, uiInputSelect, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button6, bootText, true, this, uiInputExtra3, &uiWidget::ReceiveEvent);
	perimeter->SetButton(mcUiPerimeter::Button3, statusText, true, 0, 0, &uiWidget::ReceiveEvent);
}
