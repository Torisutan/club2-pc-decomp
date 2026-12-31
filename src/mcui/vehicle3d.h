// The class names and PrepareForUsage are in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef MCUI_VEHICLE3D_H
#define MCUI_VEHICLE3D_H

#include "mcui/flowcontrol.h"
#include "ui/widget.h"

// Shows a picture of the selected option of a flow control.
class mcUiIconBase : public uiWidget {
public:
	virtual const char *GetClassName() { return "mcUiIconBase"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiIconBase", name)) return true; return uiWidget::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual void Unknown36();
	virtual void PrepareForUsage();                      // after the last picture has been added

	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x0045AB50

private:
	bool Unknown48;
	datRef<mcUiFlowControl> FlowControl;                 // +0x4C
	char Unknown50[0x2C];
};

// Shows the model of a car.
class mcUiVehicle3d : public mcUiIconBase {
public:
	mcUiVehicle3d(const char *name, int priority);       // 0x004264B0

	virtual const char *GetClassName() { return "mcUiVehicle3d"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiVehicle3d", name)) return true; return mcUiIconBase::IsClass(name); }

	void AddVehicle(int, const char *name, int, int car);	// 0x00457790

	char Unknown7C[0x6D4];
	const char *SmokeName;                               // +0x750, of the widget with the smoke behind the car
	char Unknown754[0x14];
};

#endif
