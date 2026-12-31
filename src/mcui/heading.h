// The class name is in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef MCUI_HEADING_H
#define MCUI_HEADING_H

#include "ui/visual.h"

// The title of a page, that flies in and out.
class mcUiHeading : public uiVisual {
public:
	mcUiHeading(const char *name, const char *text, int priority);	// 0x00450290

	virtual const char *GetClassName() { return "mcUiHeading"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiHeading", name)) return true; return uiVisual::IsClass(name); }

	void Show(bool atOnce);                              // 0x0044FE10
	void Hide(bool atOnce);                              // 0x0044FE90

private:
	char Unknown58[0x68];
};

#endif
