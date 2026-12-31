// The class name is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCUI_CENTRALMENU_H
#define MCUI_CENTRALMENU_H

#include "mcui/flowcontrol.h"
#include "ui/group.h"

// The menu in the middle of the screen.
class mcUiCentralMenu : public uiGroup {
public:
	mcUiCentralMenu(const char *name, int priority);     // 0x004530A0

	virtual const char *GetClassName() { return "mcUiCentralMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiCentralMenu", name)) return true; return uiGroup::IsClass(name); }

	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x004523B0
	bool FUN_00450530();                                 // whether it moves in or out, a guess
	bool FUN_00450560();                                 // goes on with the movement; whether it is at its end, a guess
	void FUN_00453620();                                 // starts to show it, a guess
	void FUN_00453660();                                 // starts to hide it, a guess

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	char Unknown50[0x1E8];
};

#endif
