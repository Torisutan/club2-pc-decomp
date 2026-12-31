// The file name (controllerconfig.cpp) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_CONTROLLERCONFIG_H
#define MCFE_CONTROLLERCONFIG_H

#include "mcui/group.h"

class mcFeControllerConfig : public mcUiGroup {
public:
	mcFeControllerConfig(const char *name, int priority);	// 0x0042F240

	void SelectFromVariables();                          // empty, one of many at 0x005C3560

private:
	int Unknown60[17];
};

#endif
