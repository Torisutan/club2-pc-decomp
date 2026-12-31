// The file name (iconmenu.c) and mcUiIconMenu are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCUI_ICONMENU_H
#define MCUI_ICONMENU_H

#include "mcui/flowcontrol.h"
#include "ui/visual.h"
#include "vector/vector4.h"

// A row of small pictures, one for each option of a flow control.
class mcUiIconMenu : public uiVisual {
public:
	mcUiIconMenu(const char *name, int priority);        // 0x00464330
	~mcUiIconMenu();                                     // 0x00463F90

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void AfterLoad();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiIconMenu"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiIconMenu", name)) return true; return uiVisual::IsClass(name); }

	virtual void Unknown38();

	bool IsSliding();                                    // 0x00463560, it comes in or leaves
	bool IsIdle();                                       // 0x00463580, ends a movement whose time is over; whether there is none
	int GetInput();                                      // 0x00463890, of the mouse. Returns how many steps
	void Move(int direction, const mcUiFlowControl::Path *from, const mcUiFlowControl::Path *to);	// 0x004652E0
	void SetFlowControl(const datRef<mcUiFlowControl> &flowControl);	// 0x00464620
	void Show();                                         // 0x004652A0
	void Hide();                                         // 0x004652C0
	void SetRegularColor(const Vector4 &color);          // 0x00463620
	void SetCursorColor(const Vector4 &color);           // 0x00463640

private:
	int Unknown58[0x3D];
};

#endif
