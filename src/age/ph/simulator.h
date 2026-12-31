// The file name is simulator.cpp; the class name is ours. Only what other files use is declared.
#ifndef PH_SIMULATOR_H
#define PH_SIMULATOR_H

#include "data/base.h"

class mcLevelSimple;
class phImpact;
class phLevel;

class phSimulator : public datBase {
public:
	phSimulator();
	virtual ~phSimulator();
	virtual void Virtual04(phImpact *impact);            // 0x00584A00
	virtual void Virtual08();                            // 0x00580B60
	virtual void Virtual0C();                            // 0x005871D0
	virtual void Virtual10();                            // 0x00586220
	virtual void Virtual14(phImpact *impact);
	virtual void Virtual18(phImpact *impact);            // 0x00584970, tells the instances about it

	void Init(phLevel *level);                           // 0x00580A90
	bool Update();
	void Reset();
	bool AddCollision(int levelIndex);                   // 0x00580B20, a static object that can hit others in this frame
	void FUN_00586300(phImpact *impact, bool);

	mcLevelSimple *Level;                                // +0x04
	int Unknown08[10];
};

extern phSimulator *PHSIM;

#endif
