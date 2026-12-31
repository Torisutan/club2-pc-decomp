// The file name (cheatcodes.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_CHEATCODES_H
#define MCFE_CHEATCODES_H

#include "mcui/group.h"

// Where the player types cheat codes.
class mcFeCheatCodes : public mcUiGroup {
public:
	mcFeCheatCodes(const char *name, int priority);       // 0x00442030

	virtual const char *GetClassName() { return "mcFeCheatCodes"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeCheatCodes", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[5];
};

#endif
