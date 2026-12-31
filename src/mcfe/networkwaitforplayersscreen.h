// The file name (networkwaitforplayersscreen.c), the class name, ReceivedNewCustomRace and ReceivedNewRaceConfig are in the exe. The other
// names are ours. Only what other files use is declared.
#ifndef MCFE_NETWORKWAITFORPLAYERSSCREEN_H
#define MCFE_NETWORKWAITFORPLAYERSSCREEN_H

#include "mcfe/hub.h"
#include "mcui/group.h"

// The players of a network game before the race.
class mcFeNetworkWaitForPlayersScreen : public mcUiGroup {
public:
	mcFeNetworkWaitForPlayersScreen(const char *name, int priority);

	void ReceivedNewCustomRace();                        // 0x00421680
	void ReceivedNewRaceConfig();                        // 0x004247E0
	void StartCountdown();                               // 0x004237A0
	void StopCountdown();                                // 0x004238C0

	int Unknown60[89];
	bool Leaving;                                        // +0x1C4, this machine has left the game, a guess
};

inline uiRef<mcFeNetworkWaitForPlayersScreen> mcFEHub::GetWaitForPlayers() const { return Widgets->WaitForPlayers; }

#endif
