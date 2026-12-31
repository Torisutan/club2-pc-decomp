// The file name (smoke.c) and the class name are in the exe. Only what other files use is declared.
#ifndef MCUI_SMOKE_H
#define MCUI_SMOKE_H

#include "ui/visual.h"

// The smoke behind the menus.
class mcUiSmoke : public uiVisual {
public:
	mcUiSmoke(const char *name, int priority);           // 0x0045F150

	virtual const char *GetClassName() { return "mcUiSmoke"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiSmoke", name)) return true; return uiVisual::IsClass(name); }

private:
	char Unknown58[0x60C];
};

#endif
