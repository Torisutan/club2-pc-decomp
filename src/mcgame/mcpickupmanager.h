// The file name is mcPickUpManager.cpp. The names are ours. Only what other files use is declared.
#ifndef MCGAME_MCPICKUPMANAGER_H
#define MCGAME_MCPICKUPMANAGER_H

class datBaseTokenizer;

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

	int GetCount() const { return Count; }

	void *Unknown04;
	unsigned short Count;                                // +0x08
	unsigned short Size;                                 // +0x0A
	int Unknown0C;
};

#endif
