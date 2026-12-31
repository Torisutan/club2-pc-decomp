// The file name (memcard.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_MEMCARD_H
#define MCFE_MEMCARD_H

#include "mcui/group.h"

// Reads and writes the saved games, and says what it does.
class mcFeMemCard : public mcUiGroup {
public:
	mcFeMemCard(const char *name, int priority);          // 0x0043B3F0

	virtual const char *GetClassName() { return "mcFeMemCard"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeMemCard", name)) return true; return mcUiGroup::IsClass(name); }

	void NewGame();                                      // 0x00439510, forgets the progress, a guess

private:
	int Unknown60[22];
};

#endif
