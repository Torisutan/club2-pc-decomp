// The class name mcCar is in the exe; its bases are known from its constructor and destructor (0x004D1DD0). The member names are ours.
// Only what other files use is declared.
#ifndef MCGAME_CAR_H
#define MCGAME_CAR_H

#include "mcgame/carsim.h"
#include "ph/inst.h"
#include "vehicle/autocar.h"
#include "vehicle/feedback.h"

class lvlTrackManager;
class mcCarAudio;
class mcCarPickups;
class mcCarModel;
class mcInput;
class vehWheelPtx;

class mcCar : public phInst, public vehAutoCar {
public:
	mcCar();
	virtual ~mcCar();

	const Vector3 &GetBackward() const { return Matrix.c; }	// our name
	vehFeedback *GetFeedback() { return Feedback; }
	vehCarSim *GetSim() const { return (vehCarSim *)Sim; }
	mcInput *GetInput() const { return (mcInput *)Input; }
	mcCarAudio *GetAudio() const { return (mcCarAudio *)Audio; }
	mcCarModel *GetModel() const { return (mcCarModel *)Model; }
	mcCarDamage *GetDamage() const { return (mcCarDamage *)Damage; }

	// Takes the car out of the level.
	void Remove();                                       // 0x004D1D80

	int TrackCount;                                      // +0x68, one for each wheel
	lvlTrackManager *Tracks;                             // +0x6C
	vehWheelPtx *WheelPtx;                               // +0x70
	int Unknown74;                                       // +0x74
	mcCarPickups *Pickups;                               // +0x78
	unsigned char Player;                                // +0x7C
	bool IsOpponent;                                     // +0x7D, driven by the computer
	bool Unknown7E;                                      // +0x7E
	bool Removed;                                        // +0x7F
};

#endif
