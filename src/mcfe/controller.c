// The file name is in the exe, next to the allocations. The rest of the class (from 0x0044A700) is not done yet.
#include "mcfe/controller.h"
#include "core/new.h"
#include "core/output.h"
#include "ui/text.h"

// #line gives an allocation its original line number, which the exe holds.

class mcFeControllerWidgets : public datRefCount {
public:
	uiRef<uiTranslatedText> Texts[mcFeController::ButtonCount];	// +0x08
};

// 0x00662718
static const char *ButtonNames[mcFeController::ButtonCount] = {
	"R1", "R2", "R3", "L1", "L2", "L3", "Up", "Down", "Left", "Right", "LeftStick", "RightStick", "X", "Triangle", "Square", "Circle",
	"Select", "Start"
};

// 0x0044B0C0
void mcFeController::CreateWidgets()
{
#line 337
	Items = NEW mcFeControllerWidgets;
	mcFeControllerWidgets *items = Items;
	for (int i = 0; i < ButtonCount; i++) {
		char name[100];
		formatf(name, sizeof(name), "button_%s", ButtonNames[i]);
#line 343
		items->Texts[i] = NEW uiTranslatedText(name, 0, 0, 0, 0, 0);
		Fades[i].SetTiming(&ButtonAnim);
	}
}
