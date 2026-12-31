// The file name is manager.cpp. aiOpponentManager and Init are in its messages; the other names are ours. Only what other files use is declared.
#ifndef MCAI_MANAGER_H
#define MCAI_MANAGER_H

#include "mcai/opponent.h"

class aiOpponentManager {
public:
	static void Create();
	static void Destroy();

	void Init(bool useResources);
	void Shutdown();
	void Update();
	void Reset();
	void Draw();

	int GetNumOpponents() const { return NumOpponents; }
	aiOpponent *GetOpponent(int index) { return &Opponents[index]; }

	int NumOpponents;                                    // +0x00
	int Unknown04;
	aiOpponent *Opponents;                               // +0x08
};

extern aiOpponentManager *OPPONENTMGR;

class aiCopManager {
public:
	static void Init();
	static void Update();
	static void Reset();
};

#endif
