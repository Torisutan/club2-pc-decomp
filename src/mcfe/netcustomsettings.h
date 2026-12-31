// The class name is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_NETCUSTOMSETTINGS_H
#define MCFE_NETCUSTOMSETTINGS_H

#include "mcui/group.h"

class mcFeNetCustomSettings : public mcUiGroup {
public:
	mcFeNetCustomSettings(const char *name, int priority);	// 0x00430290

	void SelectFromVariables();                          // 0x004305F0, every list shows what its uiVariable holds

private:
	int Unknown60;
};

#endif
