// The file name (usernames.c) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_USERNAMES_H
#define MCFE_USERNAMES_H

#include "mcui/group.h"

// The names that the player can log in with.
class mcFeUserNames : public mcUiGroup {
public:
	mcFeUserNames(const char *name, int priority);        // 0x0043CAC0

	virtual const char *GetClassName() { return "mcFeUserNames"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeUserNames", name)) return true; return mcUiGroup::IsClass(name); }

private:
	int Unknown60[4];
};

#endif
