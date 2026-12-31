// The file name is chunks.cpp; the names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_CHUNKS_H
#define MCEFFECTS_CHUNKS_H

// The pieces that fly off when something breaks.
class mcChunkMgr {
public:
	mcChunkMgr();

	void Load();                                         // 0x00504AA0
	void Destroy();                                      // 0x00504D70, deletes this

	void Update();
	void Reset();
	void Draw();                                         // 0x00503FA0

	char Unknown00000[0x10274];
};

extern mcChunkMgr *CHUNKMGR;

#endif
