// The file name (credits.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_CREDITS_H
#define MCFE_CREDITS_H

#include "mcui/group.h"

// The names of those who made the game.
class mcFeGameCredits : public mcUiGroup {
public:
	mcFeGameCredits(const char *name, int priority);      // 0x00443DC0

	virtual const char *GetClassName() { return "mcFeGameCredits"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeGameCredits", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[90];
};

#endif
