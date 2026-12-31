// Functions of src/mcfe/networkwaitforplayersscreen.c that are not exact yet.
#include "mcfe/networkwaitforplayersscreen.h"
#include "core/output.h"
#include "mcgame/netmgr.h"

// One instruction differs, in the second loop: the exe has test edx, edi for IsValid, here it is test edi, edx. 10 variants tried.
// Takes the team from the last players of a team that has too many for the new number of players.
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
