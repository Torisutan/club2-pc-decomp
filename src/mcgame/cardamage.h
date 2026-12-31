// The code is around 0x004CFC40. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARDAMAGE_H
#define MCGAME_CARDAMAGE_H

#include "vehicle/damage.h"

class mcCar;

class mcCarDamage : public vehDamage {
public:
	mcCarDamage();

	virtual void AddDamage(float damage);                // 0x004CFD10

	void Init(mcCar *car, const char *name);             // 0x004CFC40

	float GetDamage() const { return Damage; }
	float GetMaxDamage() const { return MaxDamage; }

	mcCar *Car;                                          // +0x10
	int Unknown14;
	float MaxDamage;                                     // +0x18, the names of these three are in FileIO
	float MedDamage;                                     // +0x1C
	float ImpactThreshold;                               // +0x20
	int Unknown24[13];
	float Damage;                                        // +0x58
	int Unknown5C[26];
	unsigned short Collisions;                           // +0xC4, a bit for each player that the car touches
};

#endif
