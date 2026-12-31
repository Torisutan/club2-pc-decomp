// The file name (lobbyderived.c) is in the exe. The other names are ours.
#ifndef MCFE_LOBBYDERIVED_H
#define MCFE_LOBBYDERIVED_H

#include "mcgame/lobby.h"

// The lobby with what the front end does with its answers.
class mcLobbyDerived : public mcLobby {
public:
	static mcLobby *Create();                            // 0x00426840
	static void Destroy();                               // 0x00426880
};

#endif
