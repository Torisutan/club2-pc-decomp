// The file name (savegameselect.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_SAVEGAMESELECT_H
#define MCFE_SAVEGAMESELECT_H

#include "mcui/group.h"

// The saved games, to go on with one or to start a new one.
class mcFeSavegameSelect : public mcUiGroup {
public:
	mcFeSavegameSelect(const char *name, int priority);   // 0x00440170

	virtual const char *GetClassName() { return "mcFeSavegameSelect"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeSavegameSelect", name)) return true; return mcUiGroup::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	// These are for the way from and to the title screen. Without it the screen looks different, a guess.
	virtual void Show(bool fromTitle);                   // +0xBC
	virtual void Hide(bool fromMenu);                    // +0xC0

private:
	int Unknown60[15];
};

#endif
