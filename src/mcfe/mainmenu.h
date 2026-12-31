// Names are ours, except the class name. Only what other files use is declared.
#ifndef MCFE_MAINMENU_H
#define MCFE_MAINMENU_H

#include "mcfe/hub.h"
#include "mcui/group.h"

class mcFeMainMenu : public mcUiGroup {
public:
	void SelectFromVariables();                          // 0x00429C70, every list shows what its uiVariable holds
	void UpdateLocks();                                  // 0x00429AA0, which cities and cars can be chosen
};

inline uiRef<mcFeMainMenu> mcFEHub::GetMainMenu() const { return Widgets->MainMenu; }

#endif
