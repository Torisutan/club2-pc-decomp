// The file name (hostselectscreen.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_HOSTSELECTSCREEN_H
#define MCFE_HOSTSELECTSCREEN_H

#include "mcui/group.h"

// The list of the network games that were found.
class mcFeHostSelectScreen : public mcUiGroup {
public:
	mcFeHostSelectScreen(const char *name, int priority); // 0x00435F00

	virtual const char *GetClassName() { return "mcFeHostSelectScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeHostSelectScreen", name)) return true; return mcUiGroup::IsClass(name); }

	void NetworkingPostQuit(int peer, int reason, bool wasHost);	// 0x00436370

private:
	int Unknown60[46];
};

#endif
