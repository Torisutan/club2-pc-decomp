// The file name (cheatcodes.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_CHEATCODES_H
#define MCFE_CHEATCODES_H

#include "mcfe/hub.h"
#include "mcui/group.h"

// Where the player types cheat codes.
class mcFeCheatCodes : public mcUiGroup {
public:
	mcFeCheatCodes(const char *name, int priority);       // 0x00442030

	// A cheat is one bit of Cheats.
	void SetCheat(int cheat, bool on);                   // 0x00441F10

	virtual const char *GetClassName() { return "mcFeCheatCodes"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeCheatCodes", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[5];
};

// The cheats that the player has typed, a bit for each.
extern int Cheats;                                       // 0x006957C0

inline uiRef<mcFeCheatCodes> mcFEHub::GetCheatCodes() const { return Widgets->CheatCodes; }

#endif
