// The class has no name in the exe. The file name and the names are ours. Only what other files use is declared.
#ifndef MCFE_KEYBOARD_H
#define MCFE_KEYBOARD_H

#include "mcui/keyboard.h"

// A keyboard in the colors of the front end.
class mcFeKeyboard : public mcUiKeyboard {
public:
	mcFeKeyboard(const char *name, int priority);        // 0x00448300
	~mcFeKeyboard();

	virtual void Update();                               // 0x004483D0

	void SetUsesMessageMode(bool on) { UsesMessageMode = on; }

private:
	bool UsesMessageMode;                // +0x8E8, a guess: the colors change with that of mcFeColors
};

#endif
