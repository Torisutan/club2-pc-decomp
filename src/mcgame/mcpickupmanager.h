// The file name is mcPickUpManager.cpp. The names are ours. Only what other files use is declared.
#ifndef MCGAME_MCPICKUPMANAGER_H
#define MCGAME_MCPICKUPMANAGER_H

#include "vector/vector3.h"

class datBaseTokenizer;
struct mcCheckpoint;
class mcRacer;

// Something that lies on the street. The names of the kinds are in the exe.
struct mcPickUp {
	enum { KIND_POWERUP, KIND_FLAG, KIND_FLAG_RETURN };

	int Unknown00;
	int Kind;                                            // +0x04
	char Unknown08[3];
	bool DisableInAIGame;                                // +0x0B, not with opponents. The name is in the exe, that it belongs to this member is a guess.
	int Unknown0C[5];
	Vector3 Position;                                    // +0x20
	int Unknown2C[7];
};

// The powerups that lie on the streets in a race.
class mcPickUpManager {
public:
	mcPickUpManager();                                   // 0x00528360
	virtual ~mcPickUpManager();                          // 0x00528380

	virtual void Init();
	virtual void Shutdown();
	virtual void Reset();
	virtual void Update();
	virtual void Draw(int player);
	virtual void Load(datBaseTokenizer &tokenizer, bool, bool);
	virtual void Virtual1C(int numCheckpoints, mcCheckpoint *checkpoints, bool boost);	// puts some near the checkpoints, a guess

	int GetCount() const { return Count; }
	mcPickUp *GetPickUp(int index);                      // 0x005282B0
	void PickUp(mcRacer *racer, int index, bool, int powerup);	// 0x005282F0

	mcPickUp *PickUps;                                   // +0x04
	unsigned short Count;                                // +0x08
	unsigned short Size;                                 // +0x0A
	int Unknown0C;
};

#endif
