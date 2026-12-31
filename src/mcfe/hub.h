// The file name is hub.c. NetworkingPostQuit and QuitFeToGame are in messages of the exe, which spell the class mcFeHUB. The other names
// are ours. Only what other files use is declared.
#ifndef MCFE_HUB_H
#define MCFE_HUB_H

#include "atl/queue.h"
#include "mcfe/colors.h"
#include "mcfe/perimeter.h"

#include <vector>

class mcFeCheatCodes;
class mcFeControllerConfig;
class mcFeFlare;
class mcFeGameCredits;
class mcFeHelpPopup;
class mcFeLanguageSelect;
class mcFeMainMenu;
class mcFeMemCard;
class mcFeNetErrorMessage;
class mcFeNetworkWaitForPlayersScreen;
class mcFeRaceOptions;
class mcFeSavegameSelect;
class mcFeSmoke;
class mcFeTitleScreen;
class mcUiAsyncIo;
class mcUiBackground;
class mcUiFlowControl;
class uiWindowedRendering;

// Everything that the hub makes.
class mcFEHubWidgets : public datRefCount {
public:
	datRef<mcUiFlowControl> FlowControl;                 // +0x08
	datRef<mcUiAsyncIo> AsyncIo;                         // +0x0C
	uiRef<uiWindowedRendering> WindowMaster;             // +0x10
	uiRef<mcUiBackground> Background;                    // +0x14
	uiRef<mcFeColors> Colors;                            // +0x18
	uiRef<mcFePerimeter> Perimeter;                      // +0x1C
	uiRef<mcFeSmoke> Smoke;                              // +0x20
	uiRef<mcFeFlare> Flare;                              // +0x24
	uiRef<uiWidget> Unknown28;                           // +0x28
	uiRef<mcFeTitleScreen> TitleScreen;                  // +0x2C
	uiRef<mcFeGameCredits> GameCredits;                  // +0x30
	uiRef<mcFeLanguageSelect> LanguageSelect;            // +0x34
	uiRef<mcFeCheatCodes> CheatCodes;                    // +0x38
	uiRef<mcFeSavegameSelect> SavegameSelect;            // +0x3C
	uiRef<mcFeMainMenu> MainMenu;                        // +0x40
	uiRef<mcFeMemCard> MemCard;                          // +0x44
	uiRef<mcFeHelpPopup> HelpPopup;                      // +0x48
	uiRef<mcFeRaceOptions> RaceOptions;                  // +0x4C
	uiRef<mcFeControllerConfig> ControllerConfig;        // +0x50
	uiRef<mcFeNetworkWaitForPlayersScreen> WaitForPlayers; // +0x54
	uiRef<uiWidget> Unknown58;                           // +0x58
	uiRef<uiWidget> Unknown5C;                           // +0x5C
	uiRef<mcFeNetErrorMessage> NetErrorMessage;          // +0x60
};

// The menus of the front end. The screens that are open are on a stack.
class mcFEHub : public datBase {
public:
	enum {
		ScreenBack = -1,                 // closes the one on top
		ScreenTitle = 10,
		ScreenSavegameSelect = 20,
		ScreenMainMenu = 30,
		ScreenGameCredits = 35,
		ScreenLanguageSelect = 36,
		ScreenCheatCodes = 37,
		ScreenRaceOptions = 40,
		ScreenWaitForPlayers = 50,
		ScreenControllerConfig = 65,
		ScreenGame = 1000,
		ScreenPopup = 0x40000000,        // leaves the one below it on the screen
		ScreenHelpPopup = ScreenPopup | 250,
		ScreenNetErrorMessage = ScreenPopup | 300
	};

	mcFEHub();
	virtual ~mcFEHub();

	void Init();
	void Update();
	void Draw();
	void Shutdown();

	void Open(int screen);
	void Back();
	int GetCurrentScreen();

	uiRef<mcFeColors> GetColors() const { return Widgets->Colors; }
	uiRef<mcFePerimeter> GetPerimeter() const { return Widgets->Perimeter; }

	datRef<mcFEHubWidgets> Widgets;      // +0x04
	uiRef<uiWidget> Unknown08;           // +0x08, updated each frame
	std::vector<int> Screens;            // +0x0C
	atQueue<int, 10> Requests;           // +0x1C, screens to open
	bool Changing;                       // +0x50, a screen comes or goes
	bool Opening;                        // +0x51
	bool Unknown52;                      // +0x52
	bool Unknown53;                      // +0x53
	int NetError;                        // +0x54
};

extern mcFEHub *HUB;

#endif
