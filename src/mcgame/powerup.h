// The file name is not known, the code is at 0x004DF550 to 0x004E0E00. The class name is ours, after mcPowerUpMgr; the names of the
// kinds are in the exe, from the text that each shows. Only what other files use is declared.
#ifndef MCGAME_POWERUP_H
#define MCGAME_POWERUP_H

#include "data/base.h"

class datParser;

// What a car can pick up in a battle and use against the others. There is one object for each kind.
class mcPowerUp : public datBase {
public:
	mcPowerUp(const char *name);                         // 0x004DF550
	virtual ~mcPowerUp();                                // empty; its deleting destructor is 0x004E16B0

	void FileIO(datParser &parser);                      // 0x004DFAA0

	int Kind;                                            // +0x04
	bool ActivateOnBump;                                 // +0x08, this and the next names are in FileIO
	bool Unknown09;
	float ActiveTime;                                    // +0x0C
	bool Shootable;                                      // +0x10
	float ShootTime;                                     // +0x14
	float ShootRange;                                    // +0x18
	float Unknown1C;
	bool DrawIcon;                                       // +0x20
	int Unknown24;                                       // what the text table returns for the name
};

class mcPowerUpNitro : public mcPowerUp {
public:
	mcPowerUpNitro();                                    // 0x004DFB40
};

class mcPowerUpIce : public mcPowerUp {
public:
	mcPowerUpIce();                                      // 0x004DFBA0
};

class mcPowerUpReverseSteer : public mcPowerUp {
public:
	mcPowerUpReverseSteer();                             // 0x004DFC10
};

class mcPowerUpSwapPosition : public mcPowerUp {
public:
	mcPowerUpSwapPosition();                             // 0x004DFC60
};

class mcPowerUpStealth : public mcPowerUp {
public:
	mcPowerUpStealth();                                  // 0x004DFC80
};

class mcPowerUpDisruptor : public mcPowerUp {
public:
	mcPowerUpDisruptor();                                // 0x004DFD90
};

class mcPowerUpShield : public mcPowerUp {
public:
	mcPowerUpShield();                                   // 0x004DFE40

	char Unknown28[0xCC];
};

class mcPowerUpQuadDamage : public mcPowerUp {
public:
	mcPowerUpQuadDamage();                               // 0x004E0930
};

class mcPowerUpBouncy : public mcPowerUp {
public:
	mcPowerUpBouncy();                                   // 0x004E0990
};

class mcPowerUpGo : public mcPowerUp {
public:
	mcPowerUpGo();                                       // 0x004E0A90
};

class mcPowerUpStop : public mcPowerUp {
public:
	mcPowerUpStop();                                     // 0x004E0AF0
};

class mcPowerUpPulse : public mcPowerUp {
public:
	mcPowerUpPulse();                                    // 0x004E0B40

	char Unknown28[0x18];
};

class mcPowerUpDecoy : public mcPowerUp {
public:
	mcPowerUpDecoy();                                    // 0x004E0C90
};

class mcPowerUpGuns : public mcPowerUp {
public:
	mcPowerUpGuns();                                     // 0x004E0CB0
};

class mcPowerUpMissile : public mcPowerUp {
public:
	mcPowerUpMissile();                                  // 0x004E0D40
};

// The names of the kinds in the files. After them come "(dontuse)" and "InvalidPowerup". 0x00662E88, our name.
extern const char *PowerUpNames[];

#endif
