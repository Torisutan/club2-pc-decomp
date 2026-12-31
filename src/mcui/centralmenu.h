// The class name is in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCUI_CENTRALMENU_H
#define MCUI_CENTRALMENU_H

#include "ui/widget.h"

// The menu in the middle of the screen.
class mcUiCentralMenu : public uiWidget {
public:
	bool FUN_00450530();                                 // whether it moves in or out, a guess
	bool FUN_00450560();                                 // goes on with the movement; whether it is at its end, a guess
	void FUN_00453620();                                 // starts to show it, a guess
	void FUN_00453660();                                 // starts to hide it, a guess
};

#endif
