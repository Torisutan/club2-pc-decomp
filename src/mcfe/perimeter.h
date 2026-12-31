// mcFePerimeter is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_PERIMETER_H
#define MCFE_PERIMETER_H

#include "mcui/perimeter.h"

class mcFePerimeter : public mcUiPerimeter {
public:
	virtual const char *GetClassName() { return "mcFePerimeter"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFePerimeter", name)) return true; return mcUiPerimeter::IsClass(name); }
};

#endif
