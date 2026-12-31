// Names are ours, except the class name. Only what other files use is declared.
#ifndef MCFE_MAINMENU_H
#define MCFE_MAINMENU_H

#include "mcfe/hub.h"
#include "mcui/group.h"

class mcFeMainMenu : public mcUiGroup {
public:
	mcFeMainMenu(const char *name, int priority);        // 0x00427970

	void SelectFromVariables();                          // 0x00429C70, every list shows what its uiVariable holds
	void UpdateLocks();                                  // 0x00429AA0, which cities and cars can be chosen

	int Unknown60[9];
	int RoamRaces[14];                                   // +0x84, by the city, for the arcade mode without a race. A guess.
	int UnknownBC[66];
};

inline uiRef<mcFeMainMenu> mcFEHub::GetMainMenu() const { return Widgets->MainMenu; }

#endif
