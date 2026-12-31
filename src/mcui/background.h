// The class name is in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef MCUI_BACKGROUND_H
#define MCUI_BACKGROUND_H

#include "ui/group.h"

// The picture behind the menus.
class mcUiBackground : public uiGroup {
public:
	mcUiBackground(const char *name, int priority, const uiRef<uiMaster> &master = 0);	// 0x0045FE90

	virtual const char *GetClassName() { return "mcUiBackground"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiBackground", name)) return true; return uiGroup::IsClass(name); }

	void SetWindow(int x, int y, int width, int height); // 0x0045FA30

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	int X;                                               // +0x50
	int Y;                                               // +0x54
	int Width;                                           // +0x58
	int Height;                                          // +0x5C
	char Unknown60[0x74];
};

#endif
