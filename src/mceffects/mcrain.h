// The file name is mcrain.cpp, the class name and Update are in the exe. The other names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_MCRAIN_H
#define MCEFFECTS_MCRAIN_H

#include "data/fileio.h"

class Matrix34;
class Vector3;

// The parts of the city where it rains, whatever the weather is.
void FUN_0050cb20();                                         // forgets them
void FUN_0050cb30(const Vector3 &center, const float &radius, const float &amount);

// The rain in the view of a player.
class mcRain : public parFileIO {
public:
	mcRain();                                            // 0x0050D700
	virtual ~mcRain();                                   // 0x0050DA30

	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName();

	void Draw();                                         // 0x0050DA50
	void Update(const Matrix34 *matrix);                 // 0x0050DC50

	char Unknown000C[0x5948];
	float Speed;                                         // +0x5954, of the car
	char Unknown5958[0x24];
	int Player;                                          // +0x597C
	bool Active;                                         // +0x5980, the weather is rainy
	int Unknown5984;
};

#endif
