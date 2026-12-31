#ifndef MCGAME_CARSIM_H
#define MCGAME_CARSIM_H

#include "vehicle/aero.h"
#include "vehicle/chassis.h"
#include "vehicle/splash.h"

class mcCar;
class mcRacer;
class mcSlipstreamEffect;

// The parts that the game adds to a car. carSSTurbo is the name of a file of the exe. The other class names are ours, and only the
// members that vehCarSim needs are here.
class mcCarAero : public vehAero {
public:
	mcCarAero();

	virtual void Reset();
	virtual void Update();
	virtual void FileIO(datParser &parser);

	Vector3 Unknown3C;
	float DragSlipstream;
};

class mcCarSplash : public vehSplash {
public:
	mcCarSplash();

	virtual void Reset();
	virtual void Update();
	virtual void Activate();
	virtual void FileIO(datParser &parser);

	float Unknown328;
	float Unknown32C;
	float Unknown330;
	float Unknown334;
};

class carNitro {
public:
	virtual ~carNitro();

	void Reset();
	void Update();
	void FileIO(datParser &parser);

	int Unknown04[15];
	bool Active;                                         // +0x40
};

class carSSTurbo {
public:
	virtual ~carSSTurbo();

	void Reset();
	void Update();
	void FileIO(datParser &parser);

	int Unknown04[25];
	float Charge;                                        // +0x68, from driving behind another car: 0 to 1
	int Unknown6C;
	bool Active;                                         // +0x70
	int Unknown74[5];
	mcSlipstreamEffect *Effect;                          // +0x88
	int Unknown8C;
	mcCar *Follower;                                     // +0x90
	mcCar *Leader;                                       // +0x94
	bool Unknown98;                                      // +0x98
};

class carAIInfo {
public:
	virtual ~carAIInfo();

	void FileIO(datParser &parser);
};

// The car of the game: a vehChassis with nitro, slipstream turbo, burnouts and wipeouts. GetClassName has the class name, FileIO names
// the settings. The other names are ours. We do not know its folder.
class vehCarSim : public vehChassis {
public:
	enum { MODE_DRIVE, MODE_UNKNOWN1, MODE_UNKNOWN2, MODE_NEUTRAL, MODE_WIPEOUT };

	vehCarSim();
	~vehCarSim();

	virtual void FileIO(datParser &parser);
	virtual void AfterLoad();
	virtual void Reset();
	virtual void Update();
	virtual void UpdateInputs();
	virtual void MakeCollider(const char *name, phInst *inst);
	virtual void MakeAero(const char *name);
	virtual void MakeFluid(const char *name);
	virtual void MakeWheels(const char *name);

	void StandUp();
	float GetSSSFactor(float speed);
	void SetMode(int mode);
	void SetGear(int direction);
	void SetCenterOfMass(const Vector3 &center);
	void SetGroundEffect(float effect);
	void PlaceOnGround();
	bool IsBike() const { return WheelCount == 2; }

	int Unknown154;
	float HillHorsepowerFactor;                          // +0x158
	float CarFrictionHandlingWipeout;
	float Unknown160;
	float LandingDampFactor;
	float AeroDampFactor;
	float MediumLod;                                     // +0x16C
	float LowLod;
	float VeryLowLod;
	float SSSValue;                                      // +0x178, what the steering is multiplied with
	float SSSThreshold;                                  // at this speed and above
	int Unknown180;
	unsigned char Assists;                               // +0x184
	bool Unknown185;
	float BurnoutThresholdSpeed;                         // +0x188
	float Unknown18C;
	float BurnoutIncreaseSpeed;
	float BurnoutDecreaseSpeed;
	float BurnoutDamageAmount;
	float BurnoutBoostSpeed;
	float Unknown1A0;
	float CenterOfMassZ;
	float CenterOfMassY;                                 // +0x1A8
	float SteeringLimit;
	float AirTime;                                       // +0x1B0, -1 in the frame of the landing
	float Unknown1B4;
	int Mode;                                            // +0x1B8
	Vector3 Direction;                                   // +0x1BC, where the car points after a wipeout
	int Unknown1C8;
	carAIInfo *AIInfo;                                   // +0x1CC
	carNitro *Nitro;
	carSSTurbo *SSTurbo;
	mcRacer *Racer;                                      // +0x1D8, who drives it
};

#endif
