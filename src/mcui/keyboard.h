// The file name (keyboard.c) is in the exe. The class has no name there: GetClassName returns "uiWidget". All names here are ours. Only what
// other files use is declared.
#ifndef MCUI_KEYBOARD_H
#define MCUI_KEYBOARD_H

#include "ui/widget.h"

// Keys on the screen to write a text with. The keyboard of the PC works too.
class mcUiKeyboard : public uiWidget {
public:
	mcUiKeyboard(const char *name, int priority);
	~mcUiKeyboard();

	virtual void HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data);
	virtual void Update();
	virtual void Draw();
	virtual void FileIO(datParser &parser);

	// Which keys Create makes. The parentheses, quotes and signs are in several groups.
	enum {
		KEYS_DIGITS = 0x01,
		KEYS_DIGITS_WITH_SIGNS = 0x02,
		KEYS_LETTERS = 0x04,
		KEYS_8 = 0x08,
		KEYS_10 = 0x10,
		KEYS_20 = 0x20,
		KEYS_SAVED_NAMES = 0x40,
		KEYS_80 = 0x80
	};
	// size is that of the text, with the 0 at its end.
	virtual void Create(int rows, int columns, int size, const char *text, int keys);

	void Show(bool atOnce);
	void Hide(bool atOnce);
	void SetText(const char *text);
	const char *GetText() const { return Text; }
	void FUN_0044e1f0();
	void FUN_0044f310();                                 // goes back to the first key

	char Unknown48[3];
	bool Accepted;                                       // +0x4B, until the owner clears it
	bool Cancelled;                                      // +0x4C
	char Unknown4D[0x1B];
	int MaxLength;                                       // +0x68
	char Unknown6C[0x1C0];
	char *Text;                                          // +0x22C
	char Unknown230[0x6B8];
};

#endif
