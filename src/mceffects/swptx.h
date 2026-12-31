// The file name is mcSwPtx.cpp; the names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_SWPTX_H
#define MCEFFECTS_SWPTX_H

class swPtxSystemBase;

class mcSwPtx {
public:
	static void Create();
	static void Destroy();                               // 0x00503A90

	void Add(swPtxSystemBase *system);                   // 0x005032A0
	void Remove(swPtxSystemBase *system);                // 0x005031B0, and deletes it
	void Update();
	void Draw();                                         // 0x00503180

	bool Unknown00;                                      // +0x00, whether it adds particles, a guess
};

extern mcSwPtx *SWPTX;

#endif
