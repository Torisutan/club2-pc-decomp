// The file name is carmodel.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARMODEL_H
#define MCGAME_CARMODEL_H

#include "vehicle/model.h"

class mcCarModel : public vehModel {
public:
	void ResetDamage();                                  // 0x004C4B90
};

void LoadCarModelIcons();
void FreeCarModelIcons();

#endif
