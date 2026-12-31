// The class name is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_RACEOPTIONS_H
#define MCFE_RACEOPTIONS_H

#include "mcui/group.h"

class mcFeRaceOptions : public mcUiGroup {
public:
	mcFeRaceOptions(const char *name, int priority);     // 0x00431CE0

	void UpdateLocks();                                  // 0x00432BA0, which cars can be chosen

private:
	int Unknown60[14];
};

#endif
