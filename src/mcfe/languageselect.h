// The file name (languageselect.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_LANGUAGESELECT_H
#define MCFE_LANGUAGESELECT_H

#include "mcui/group.h"

// The language of the texts.
class mcFeLanguageSelect : public mcUiGroup {
public:
	mcFeLanguageSelect(const char *name, int priority);   // 0x004415E0

	virtual const char *GetClassName() { return "mcFeLanguageSelect"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeLanguageSelect", name)) return true; return mcUiGroup::IsClass(name); }

	int Unknown60[8];
	bool Unknown80;
	bool FirstStart;                                     // +0x81, the player has to choose before anything else, a guess
	int Unknown84[5];
};

#endif
