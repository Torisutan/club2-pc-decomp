// The class name is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_RACEOPTIONS_H
#define MCFE_RACEOPTIONS_H

#include "mcui/group.h"

class mcFeRaceOptions : public mcUiGroup {
public:
	void UpdateLocks();                                  // 0x00432BA0, which cars can be chosen
};

#endif
