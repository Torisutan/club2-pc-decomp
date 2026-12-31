// The file name (controller.c) and mcFeController are in the exe. The other names are ours. Only what is matched so far and the layout is
// declared.
#ifndef MCFE_CONTROLLER_H
#define MCFE_CONTROLLER_H

#include "mcfe/fade.h"
#include "ui/group.h"
#include "vector/vector4.h"

class mcFeControllerWidgets;

// Shows what each button of the controller does. When the configuration changes, only the texts that become different fade.
class mcFeController : public uiGroup {
public:
	enum { ConfigCount = 6, ButtonCount = 18 };          // the buttons of the PlayStation 2

	mcFeController(const char *name, int priority);      // 0x0044AD10
	~mcFeController();                                   // 0x0044AE10

	virtual void Update();                               // 0x0044AE40
	virtual void FileIO(datParser &parser);              // 0x0044AB20
	virtual const char *GetClassName() { return "mcFeController"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcFeController", name)) return true; return uiGroup::IsClass(name); }

	virtual void Show();                                 // 0x0044AAA0
	virtual void Hide();                                 // 0x0044AAC0
	virtual bool IsMoving();                             // 0x0044AAF0

	void SetConfig(int config, bool atOnce);             // 0x0044AC30

protected:
	virtual void CreateWidgets();
	virtual void DeleteWidgets();

private:
	datRef<mcFeControllerWidgets> Items;                 // +0x50
	const char *ActionNames[ConfigCount][ButtonCount];   // +0x54, texts of the string table
	mcFeFade Fades[ButtonCount];                         // +0x204
	mcFeFadeTiming ButtonAnim;                           // +0x3B4
	Vector4 TextColor;                                   // +0x3BC
	Vector4 ShadowColor;                                 // +0x3CC
	float TextScale;                                     // +0x3DC
	int ShadowOffsetX;                                   // +0x3E0
	int ShadowOffsetY;                                   // +0x3E4
	int Config;                                          // +0x3E8
	int LastConfig;                                      // +0x3EC
};

#endif
