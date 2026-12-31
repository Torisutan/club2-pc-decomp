// The code is before 0x004CF2C0. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARPICKUPS_H
#define MCGAME_CARPICKUPS_H

// The things that a car has picked up: a flag, and the power-ups of a battle.
class mcCarPickups {
public:
	enum { NoPowerup = 16 };

	int GetActivePowerup();                              // 0x004CEC60

	char Unknown00[0x29];
	bool HasFlag;                                        // +0x29
	char Unknown2A[0xA];
	int Powerup;                                         // +0x34, waiting to be used
};

#endif
