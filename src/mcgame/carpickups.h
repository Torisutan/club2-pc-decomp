// The code is before 0x004CF2C0. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARPICKUPS_H
#define MCGAME_CARPICKUPS_H

class mcCar;

// The things that a car has picked up: a flag, and the power-ups of a battle.
class mcCarPickups {
public:
	enum { NoPowerup = 16 };

	mcCarPickups();
	virtual ~mcCarPickups();

	void Init(int player, mcCar *car, const char *name); // 0x004CEBA0, merged by LINK with carNitro::Init
	bool CanLoseFlag() const { return FlagRace && FlagDelay <= 0.0f; }	// not inlined at 0x004687A0
	int GetActivePowerup();                              // 0x004CEC60
	bool CanUsePowerup();                                // 0x004CEC80
	void Draw();                                         // 0x004CEE40
	void UsePowerup(bool backwards);                     // 0x004CF530, the meaning of the parameter is a guess

	char Unknown04[0x25];
	bool HasFlag;                                        // +0x29
	bool Unknown2A;
	float FlagDelay;                                     // +0x2C, until another car can take the flag
	bool FlagRace;                                       // +0x30, the type of the race is 10
	int Powerup;                                         // +0x34, waiting to be used
	int Unknown38[11];
};

#endif
