// The file name (networkwaitforplayersscreen.c), the class names mcFeNetworkWaitForPlayersScreen and mcFeChatListMenu, AddItem,
// ReceivedNewCustomRace, ReceivedNewRaceConfig, AutoAssignColorsForNeutralTeamMembers, NetworkingPostQuit, UpdateRaceInfo,
// UpdateAllowedCars and mLines (Lines) are in the exe. The other names are ours.
#ifndef MCFE_NETWORKWAITFORPLAYERSSCREEN_H
#define MCFE_NETWORKWAITFORPLAYERSSCREEN_H

#include "mcfe/fade.h"
#include "mcfe/hub.h"
#include "mcfe/listmenu.h"
#include "mcgame/mcdata.h"
#include "mcui/group.h"

class mcFeNetworkWaitForPlayersWidgets;

// The players with their connection and their car. The player of this machine can change his car in the list. The exe has only the class
// name of the base.
class mcFePlayerListMenu : public mcUiListMenu {
public:
	mcFePlayerListMenu(const char *name, int priority);
	~mcFePlayerListMenu();

	virtual void Update();                               // 0x004246D0
	virtual void FileIO(datParser &parser);
	virtual void Clear(bool onlyNext);
	virtual void UpdateInput();                          // 0x004233F0
	virtual void GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse);

	// connection is one of the PING_ values of mcFeInternet. The last argument is not used.
	void AddPlayer(__int64 key, const wchar_t *name, int car, bool local, bool valid, int connection, int unused);
	void Reset();
	void SendCar(bool now);

	enum { MaxCars = 32 };
	enum { ColumnConnection, ColumnName, ColumnLeft, ColumnCar, ColumnRight, NumColumns };
	enum { TextureNone, TextureArrowLeft, TextureArrowRight, TexturePingError, TexturePingUnknown, TexturePingPending, TexturePing0, TexturePing1,
		TexturePing2, TexturePing3, TexturePing4, TextureCount };
	enum { NumTeams = 3 };

private:
	bool IsMouseOnArrow(bool left);

	gfxTexture *Textures[TextureCount];  // +0x1E8
	int LocalRow;                        // +0x214, the player of this machine
	unsigned int ValidMask;              // +0x218
	int RowCount;                        // +0x21C
	int CarCount;                        // +0x220
	bool CanChangeCar;                   // +0x224
	float CarChangeTime;                 // +0x228, or 0 if the others know the car
	int Cars[MaxCars];                   // +0x22C, the ones to choose from
	Vector4 Multiplier;                  // +0x2AC
	Vector4 TeamColors[NumTeams];        // +0x2BC
	Vector4 CursorTeamColors[NumTeams];  // +0x2EC
};

// The last lines of the chat, in the colors of the players.
class mcFeChatListMenu : public mcFeListMenu {
public:
	mcFeChatListMenu(const char *name, int priority);
	~mcFeChatListMenu();

	virtual void Update();
	virtual void FileIO(datParser &parser);
	virtual void GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse);

	void AddItem(int player, const wchar_t *name, const char *text);	// 0x004226C0
	void Reset() { LineCount = 0; }

	enum { MaxLines = 8, LineLength = 51 };

private:
	unsigned int LineCount;              // +0x200
	wchar_t Lines[MaxLines][LineLength];	// +0x204
	unsigned char LinePlayers[MaxLines]; // +0x534
	Vector4 LineColors[mcRaceConfig::MaxPlayers];	// +0x53C, "LineColor0" and so on in the tuning file
};

// The players of a network game before the race.
class mcFeNetworkWaitForPlayersScreen : public mcUiGroup {
public:
	mcFeNetworkWaitForPlayersScreen(const char *name, int priority);

	virtual void Draw();
	virtual void FileIO(datParser &parser);
	virtual void Hide();                                 // 0x00422F50
	virtual bool IsMoving();                             // 0x00422FF0
	virtual bool AcceptsInput();
	virtual bool HasAcceptSound();

	void ReceivedNewCustomRace();
	void ReceivedNewRaceConfig();                        // 0x004247E0
	void StartCountdown();                               // 0x004237A0
	void StopCountdown();                                // 0x004238C0

	void ResetCountdown();                               // 0x00422ED0, a guess
	void HandleHostInfo(netPacket *packet, const netAddress &from);
	void AddChatMessage(const char *text, int player, const wchar_t *name);	// 0x00422EF0
	void NetworkingPostQuit(int peer, int reason, bool wasHost);	// 0x00424860

	void Leave();
	void RemoveExtraTeamMembers(bool onlyPresent);
	void AutoAssignColorsForNeutralTeamMembers();

	enum { StateSearching = 2, StateJoining = 3, StateWaiting = 4, StateLeft = 15, State16 = 16 };

	mcFeNetworkWaitForPlayersWidgets *Widgets;           // +0x60
	Vector4 DescriptionTextColor;                        // +0x64
	Vector4 WaitingForDataTextColor;                     // +0x74
	Vector4 RaceStartingTextColor;                       // +0x84
	Vector4 TextShadowColor;                             // +0x94
	Vector4 DescriptionTextShadowColor;                  // +0xA4
	float StateTime;                                     // +0xB4, when it began to search or to join
	float TextScale;                                     // +0xB8
	float RaceStartTextScale;                            // +0xBC
	int ShadowOffsetX, ShadowOffsetY;                    // +0xC0
	mcFeFadeTiming DescriptionTextAnim;                  // +0xC8
	mcFeFadeTiming WaitingForDataTextAnim;               // +0xD0
	mcFeFadeTiming RaceStartingAnimConfig;               // +0xD8
	mcFeFade Fades[9];                                   // +0xE0
	bool HasRaceConfig;                                  // +0x1B8
	bool Unknown1B9;                                     // +0x1B9
	bool Unknown1BA;                                     // +0x1BA
	bool Unknown1BB;                                     // +0x1BB
	int Unknown1BC;                                      // +0x1BC
	int State;                                           // +0x1C0
	bool Leaving;                                        // +0x1C4, this machine has left the game, a guess
	bool Unknown1C5;                                     // +0x1C5
	unsigned int CountdownStart;                         // +0x1C8, or 0 without a countdown
	int Unknown1CC[3];                                   // +0x1CC
};

inline uiRef<mcFeNetworkWaitForPlayersScreen> mcFEHub::GetWaitForPlayers() const { return Widgets->WaitForPlayers; }

#endif
