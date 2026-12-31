// The file name is manager.cpp. aiOpponentManager and Init are in its messages, and so are aiCopMgr, AddCop and AddRespawnImmuneArea; the other names are ours. Only what other files use is declared.
#ifndef MCAI_MANAGER_H
#define MCAI_MANAGER_H

#include "mcai/opponent.h"

class aiCop;
class aiCopHelicopter;
struct mcAutoCopNode;

class aiOpponentManager {
public:
	static void Create();
	static void Destroy();

	void Init(bool useResources);
	void Shutdown();
	void Update();
	void Reset();
	void Draw();
	void FUN_004aa000();                                 // calls Virtual14 of what each opponent does

	int GetNumOpponents() const { return NumOpponents; }
	aiOpponent *GetOpponent(int index) { return &Opponents[index]; }

	int NumOpponents;                                    // +0x00
	int Unknown04;
	aiOpponent *Opponents;                               // +0x08
};

extern aiOpponentManager *OPPONENTMGR;

// How many cops are after a player. Our name.
struct aiPursuit {
	mcRacer *Racer;
	int Unknown04;
};

class aiCopMgr {
public:
	static void Init();
	static void Update();
	static void Reset();
	static void Draw();                                  // 0x004AA920
	static bool AddCop(aiCop *cop);
	static bool AddCop(aiCopHelicopter *helicopter);
	static bool AddRespawnImmuneArea(mcAutoCopNode *area);
	static aiPursuit *FindPursuit(mcRacer *racer);       // 0x004AA640, 0 without one
	static int CountPursuers(aiPursuit *pursuit);        // 0x004AA670, those whose cars still run
	static int CountPursuers(const mcRacer *racer);      // 0x004AA7E0, the police cars after it that still run
	static void FUN_004aa950();                          // draws something else of the cops, after the reflections
};

#endif
