// The code is before 0x004CF2C0. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARPICKUPS_H
#define MCGAME_CARPICKUPS_H

class Vector3;
class mcCar;

// The things that a car has picked up: a flag, and the power-ups of a battle.
class mcCarPickups {
public:
	// The names are in the exe.
	enum { PowerupStealthMode = 4, PowerupShield = 6, NoPowerup = 16 };

	mcCarPickups();
	virtual ~mcCarPickups();

	void Init(int player, mcCar *car, const char *name); // 0x004CEBA0, merged by LINK with carNitro::Init
	bool CanLoseFlag() const { return FlagRace && FlagDelay <= 0.0f; }	// not inlined at 0x004687A0
	bool IsFlagDelayOver() const { return FlagDelay <= 0.0f; }	// not inlined at 0x00468780
	void TakeFlag();                                     // 0x004CEE00, with the delay
	void ReturnFlag();                                   // 0x004CEE10
	void DropFlag();                                     // 0x004CEE30
	int GetActivePowerup();                              // 0x004CEC60
	bool CanUsePowerup();                                // 0x004CEC80
	void Draw();                                         // 0x004CEE40
	bool TakePowerup(int powerup, const Vector3 *position, bool);	// 0x004CF1B0
	void UsePowerup(bool backwards);                     // 0x004CF530, the meaning of the parameter is a guess

	void ShootPlayer(mcCar *target, int powerup);        // 0x004CEDD0
	void SwapAndTriggerPickup(int player, int target, int powerup);	// 0x004CF3C0, player: less than 0 for nobody

	char Unknown04[0x25];
	bool HasFlag;                                        // +0x29
	bool LosesFlag;                                      // +0x2A, the car has to drop it
	float FlagDelay;                                     // +0x2C, until another car can take the flag
	bool FlagRace;                                       // +0x30, the type of the race is 10
	int Powerup;                                         // +0x34, waiting to be used
	int Unknown38[9];
	int Unknown5C;                                       // +0x5C, not 0 while one is in use, a guess
	int Unknown60;
};

#endif
