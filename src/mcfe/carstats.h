// The file name (carstats.cpp) and the class name are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCFE_CARSTATS_H
#define MCFE_CARSTATS_H

#include "mcui/flowcontrol.h"
#include "mcui/vehicle3d.h"
#include "ui/visual.h"

class gfxTexture;

// The bars for the speed, the handling and so on of the car that is chosen.
class mcFeCarStats : public uiVisual {
public:
	mcFeCarStats(const char *name, int priority);        // 0x0044A190

	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x0044A110
	void SetVehicles(const uiRef<mcUiVehicle3d> &vehicles);	// 0x0044A150
	void AddVehicle(const char *name, int vehicle);
	void AddLogo(const char *name);                      // 0x00448530, of a maker of cars or parts
	void Show();                                         // 0x004486D0

	void Hide();                                         // 0x004486E0
	float GetOpacity();                                  // 0x00448680
	gfxTexture *GetLogo();                               // 0x004486A0, of the maker of the car, or 0

private:
	enum { MaxVehicles = 32 };

	struct Vehicle {
		const char *Name;                // +0x00
		int Id;                          // +0x04, of mcUiVehicle3d
		int Unknown08[5];
	};

	int Unknown58[51];
	Vehicle Vehicles[MaxVehicles];                       // +0x124
	int NumVehicles;                                     // +0x4A4
	int Unknown4A8[92];
};

#endif
