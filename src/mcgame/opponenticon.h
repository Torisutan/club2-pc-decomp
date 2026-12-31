// The file name is opponenticon.c. The class name and the names of the members with m_ are in the exe. Only what other files
// use is declared; the other names are ours.
#ifndef MCGAME_OPPONENTICON_H
#define MCGAME_OPPONENTICON_H

#include "data/fileio.h"
#include "vector/vector4.h"

// The settings of the icons above the cars.
class mcIconGlobal : public parFileIO {
public:
	enum { NumColors = 5 };

	Vector4 m_laserStartColor[NumColors];                // +0x0C
	Vector4 m_laserEndColor[NumColors];                  // +0x5C
	Vector4 m_iconColor[NumColors];                      // +0xAC
	int Unknown0FC[6];
};

void CreateOpponentIcon();
void DestroyOpponentIcon();

extern mcIconGlobal *ICONGLOBAL;                             // 0x006993D4, our name

#endif
