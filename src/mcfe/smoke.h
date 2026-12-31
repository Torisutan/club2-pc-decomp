// The class name is in the exe. The file name is ours. Only what other files use is declared.
#ifndef MCFE_SMOKE_H
#define MCFE_SMOKE_H

#include "mcui/smoke.h"

// The smoke in the colors of the front end.
class mcFeSmoke : public mcUiSmoke {
public:
	mcFeSmoke(const char *name, int priority);            // 0x00445DE0

	virtual const char *GetClassName() { return "mcFeSmoke"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeSmoke", name)) return true; return mcUiSmoke::IsClass(name); }
};

#endif
