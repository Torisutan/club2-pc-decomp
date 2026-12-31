// The file name is simulator.cpp; the class name is ours. Only what other files use is declared.
#ifndef PH_SIMULATOR_H
#define PH_SIMULATOR_H

#include "data/base.h"

class mcLevelSimple;
class phLevel;

class phSimulator : public datBase {
public:
	phSimulator();
	virtual ~phSimulator();
	virtual void Virtual04();                            // 0x00584A00
	virtual void Virtual08();                            // 0x00580B60

	void Init(phLevel *level);                           // 0x00580A90
	bool Update();
	void Reset();

	mcLevelSimple *Level;                                // +0x04
	int Unknown08[10];
};

extern phSimulator *PHSIM;

#endif
