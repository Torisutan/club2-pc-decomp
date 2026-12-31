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
	void Explode();                                      // 0x004CF740, sparks and a sound

	float GetDamage() const { return Damage; }
	float GetMaxDamage() const { return MaxDamage; }

	mcCar *Car;                                          // +0x10
	int Unknown14;
	float MaxDamage;                                     // +0x18, the names of these three are in FileIO
	float MedDamage;                                     // +0x1C
	float ImpactThreshold;                               // +0x20
	int Unknown24[9];
	float DamageScale;                                   // +0x48, for AddDamage
	float Unknown4C;                                     // +0x4C, probably another one
	int Unknown50[2];
	float Damage;                                        // +0x58
	float NewDamage;                                     // +0x5C, a guess
	float Unknown60;
	int Unknown64[23];
	bool IsBike;                                         // +0xC0, set by the races for the flag and the bomb
	bool UnknownC1[3];
	unsigned short Collisions;                           // +0xC4, a bit for each player that the car touches
};

#endif
