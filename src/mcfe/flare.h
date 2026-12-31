// The class name is in the exe. The file name is ours. Only what other files use is declared.
#ifndef MCFE_FLARE_H
#define MCFE_FLARE_H

#include "ui/visual.h"

// The light that runs along the frame of the screen.
class mcFeFlare : public uiVisual {
public:
	mcFeFlare(const char *name, int priority);            // 0x00445D00

	virtual const char *GetClassName() { return "mcFeFlare"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeFlare", name)) return true; return uiVisual::IsClass(name); }

private:
	int Unknown58[18];
};

#endif
