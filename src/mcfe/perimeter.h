// mcFePerimeter is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_PERIMETER_H
#define MCFE_PERIMETER_H

#include "mcui/perimeter.h"

class mcFePerimeter : public mcUiPerimeter {
public:
	enum Layout {
		LayoutTitle, LayoutSavegameSelect, LayoutMainMenu, LayoutControllerConfig, LayoutWaitForPlayers, LayoutHostSelect,
		LayoutNetworkLogin, LayoutGameCredits, LayoutLanguageSelect, LayoutCheatCodes
	};
	// The animations from one layout to another. From the main menu to most of the others, and back.
	enum Transition {
		TitleToSavegameSelect, SavegameSelectToTitle,
		ToMainMenu, FromMainMenu,
		ToControllerConfig, FromControllerConfig,
		ToWaitForPlayers, FromWaitForPlayers,
		ToHostSelect, FromHostSelect,
		HostSelectToWaitForPlayers, WaitForPlayersToHostSelect,
		ToNetworkLogin, FromNetworkLogin,
		ToGameCredits, FromGameCredits,
		ToLanguageSelect, FromLanguageSelect,
		ToCheatCodes, FromCheatCodes,
		ToSavegameSelect
	};

	mcFePerimeter(const char *name, int priority);       // 0x004388B0

	virtual const char *GetClassName() { return "mcFePerimeter"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFePerimeter", name)) return true; return mcUiPerimeter::IsClass(name); }

	void SetLayout(int layout, int transition, bool animate);	// 0x004390B0

private:
	char UnknownF8[0x958];
};

#endif
