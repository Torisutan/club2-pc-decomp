// The file name is mcSwPtx.cpp; the names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_SWPTX_H
#define MCEFFECTS_SWPTX_H

class mcSwPtx {
public:
	static void Create();
	static void Destroy();                               // 0x00503A90

	void Update();
	void Draw();                                         // 0x00503180
};

extern mcSwPtx *SWPTX;

#endif
