// The class name is in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef MCUI_NAVIGATOR_H
#define MCUI_NAVIGATOR_H

#include "mcui/centralmenu.h"
#include "mcui/flowcontrol.h"
#include "ui/input.h"
#include "ui/widget.h"

// Moves through the options of a flow control with the keys of an input, and tells the widgets that show them.
class mcUiNavigator : public uiWidget {
public:
	mcUiNavigator(const char *name, const datRef<mcUiFlowControl> &flowControl, const uiRef<mcUiCentralMenu> &menu,
		const uiRef<uiWidget> &icons = 0, const uiRef<uiWidget> &list = 0);	// 0x0045A230

	virtual const char *GetClassName() { return "mcUiNavigator"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiNavigator", name)) return true; return uiWidget::IsClass(name); }

	virtual bool IsIdle(bool);                           // none of the widgets moves

	void SetVehicles(const uiRef<uiWidget> &vehicles);   // 0x0045A140
	void SetInput(const uiRef<uiInput> &input);          // 0x0045A1A0

private:
	uiRef<mcUiCentralMenu> Menu;                         // +0x48
	uiRef<uiWidget> Icons;                               // +0x4C, a guess
	uiRef<uiWidget> List;                                // +0x50, a guess
	uiRef<uiWidget> Vehicles;                            // +0x54
	datRef<mcUiFlowControl> FlowControl;                 // +0x58
	uiRef<uiInput> Input;                                // +0x5C
	int Unknown60;
	bool Unknown64;
	int Unknown68;
};

#endif
