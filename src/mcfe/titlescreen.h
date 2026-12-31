// The file name (titlescreen.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_TITLESCREEN_H
#define MCFE_TITLESCREEN_H

#include "mcui/group.h"

// The first screen, which asks for a key.
class mcFeTitleScreen : public mcUiGroup {
public:
	mcFeTitleScreen(const char *name, int priority);      // 0x00444AA0

	virtual const char *GetClassName() { return "mcFeTitleScreen"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeTitleScreen", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual void Show(bool first);                       // first: when the front end comes up

private:
	int Unknown60[19];
};

#endif
