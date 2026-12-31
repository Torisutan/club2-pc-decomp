// The file name (perimeter.c) and mcUiPerimeter are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCUI_PERIMETER_H
#define MCUI_PERIMETER_H

#include "ui/group.h"

#include <wchar.h>

// The frame around the screen, with the help texts of the buttons.
class mcUiPerimeter : public uiGroup {
public:
	enum { ButtonAccept, ButtonCancel, Button2, Button3, Button4, Button5, Button6, Button7, Button8, ButtonCount };

	mcUiPerimeter(const char *name, int priority);       // 0x0045B920

	virtual const char *GetClassName() { return "mcUiPerimeter"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiPerimeter", name)) return true; return uiGroup::IsClass(name); }

	// The text is one of the string table if translated is set. A click on it sends the event to the receiver.
	virtual void SetButton(int button, const char *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);
	virtual void SetButton(int button, const wchar_t *text, bool translated, uiRef<uiWidget> receiver, unsigned int event, uiEventMethod method);

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	char Unknown50[0xA8];
};

#endif
