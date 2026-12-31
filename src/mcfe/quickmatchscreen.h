// The file name (quickmatchscreen.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_QUICKMATCHSCREEN_H
#define MCFE_QUICKMATCHSCREEN_H

#include "mcui/group.h"

// The settings for the search for an internet game.
class mcFeQuickMatchScreen : public mcUiGroup {
public:
	mcFeQuickMatchScreen(const char *name, int priority); // 0x0043E250

	virtual const char *GetClassName() { return "mcFeQuickMatchScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeQuickMatchScreen", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[4];
};

#endif
