// The class name is in the exe. The file name is ours. Only what other files use is declared.
#ifndef MCFE_LOGOSCROLL_H
#define MCFE_LOGOSCROLL_H

#include "ui/visual.h"

// The logos that go by in the main menu.
class mcFeLogoScroll : public uiVisual {
public:
	mcFeLogoScroll(const char *name, int priority);       // 0x0043BFC0

	virtual const char *GetClassName() { return "mcFeLogoScroll"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeLogoScroll", name)) return true; return uiVisual::IsClass(name); }

private:
	int Unknown58[1745];
};

#endif
