// The file name (networkloginscreen.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_NETWORKLOGINSCREEN_H
#define MCFE_NETWORKLOGINSCREEN_H

#include "mcui/group.h"

// Where the player logs in for internet games.
class mcFeNetworkLoginScreen : public mcUiGroup {
public:
	mcFeNetworkLoginScreen(const char *name, int priority); // 0x0043D4A0

	virtual const char *GetClassName() { return "mcFeNetworkLoginScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeNetworkLoginScreen", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[57];
};

#endif
