// The file name is lobby.cpp and the class name mcLobby is in its messages. p_mcLobby is in the community list. Only what other files use is
// declared, without the names of the virtual functions of which nothing is known.
#ifndef MCGAME_LOBBY_H
#define MCGAME_LOBBY_H

#include "gamespy/sb_serverbrowsing.h"

class netAddress;

// A list with one pointer to the next in each entry.
template <class T> class mcLobbyList {
public:
	struct Node {
		T Data;
		Node *Next;
	};

	T &operator[](int index);                            // the one with this number

	Node *First;
	Node *Last;
	int Count;
};

// The exe has it for the servers at 0x00418FC0.
template <class T> T &mcLobbyList<T>::operator[](int index)
{
	Node *node = First;
	while (index) {
		index--;
		node = node->Next;
	}
	return node->Data;
}

// A game in the list of games.
struct mcLobbyServer {
	int Unknown00[3];
	SBServer Server;                                     // +0x0C
	int Unknown10;
};

// What the list of games says about our own game.
struct mcLobbyMatch {
	bool HasPassword;                                    // +0x00
	int City;                                            // +0x04
	int Type;
	int Hook;                                            // +0x0C, the hookman
	int Race;
	int Team;                                            // +0x14
	int TimeOfDay;
	int Weather;                                         // +0x1C
	int Powerups;
	int Cars;                                            // +0x24
};

// The connection to the servers of GameSpy: chat rooms, the list of games, and the report of our own game.
class mcLobby {
public:
	virtual ~mcLobby();
	virtual void Unknown04();
	virtual void Unknown08();
	virtual void HandleListingGames();                   // +0x0C, these names are in the messages or the community list
	virtual void HandleListGroupRooms();
	virtual void HandleJoinRoom();
	virtual void HandleCreateStagingRoom();
	virtual void Unknown1C();
	virtual void Unknown20();
	virtual void Unknown24();
	virtual void Unknown28();
	virtual void Unknown2C();
	virtual void Unknown30();
	virtual void Unknown34();
	virtual void Unknown38();
	virtual void Unknown3C();
	virtual void Unknown40();
	virtual void Unknown44();
	virtual void HandlePlayerLeft();                     // +0x48
	virtual void Unknown4C();
	virtual void Unknown50();
	virtual void HandlePlayerChangedNick();              // +0x54
	virtual void Unknown58();
	virtual void Unknown5C();
	virtual void Unknown60();
	virtual void Unknown64();
	virtual void Unknown68();
	virtual void Unknown6C();
	virtual void Unknown70();
	virtual void HandleQRPlayerKey();                    // +0x74
	virtual void Unknown78();
	virtual void Unknown7C();
	virtual void Unknown80();
	virtual void Unknown84();
	virtual void Unknown88();
	virtual void Unknown8C();
	virtual void Unknown90();
	virtual void Unknown94();
	virtual void Unknown98();
	// A packet for GameSpy that came to the port of the game. Our names.
	virtual void ReceiveGameSpyPacket(const char *data, int size, const netAddress &from);	// +0x9C
	virtual void ReceiveNatPacket(const char *data, int size, const netAddress &from);	// +0xA0

	unsigned int GetPublicIP();                          // 0x005384E0
	void SendNatCookie(const netAddress &to, int cookie);	// 0x00538510, by way of the server
	void BeginNat(int cookie, int index, void *user);    // 0x00538590, opens a way to a computer behind a router
	void StopNat(int cookie);                            // 0x005385D0
	bool StartReporting();                               // 0x00538600, puts Match in the list of games
	void MatchChanged();                                 // 0x00538640
	bool StopReporting();                                // 0x00539720
	bool Init(const char *name, const char *key);        // 0x005387C0
	void Shutdown();                                     // 0x005397B0
	void Update();                                       // 0x00538C50
	void Draw();                                         // 0x005C3560, empty
	void StartListing(const char *filter);               // 0x005395D0
	void StopListing();                                  // 0x00539610

	int Unknown004[102];
	int NatEnabled;                                      // +0x19C, a guess
	int NatTimeout;                                      // +0x1A0
	int Unknown1A4[69];
	mcLobbyList<mcLobbyServer> Servers;                  // +0x2B8
	int Unknown2C4[14];
	bool Listing;                                        // +0x2FC
	bool ListComplete;                                   // +0x2FD
	int Unknown300[2];
	mcLobbyMatch Match;                                  // +0x308
};

extern mcLobby *p_mcLobby;                               // 0x006C2C40

#endif
