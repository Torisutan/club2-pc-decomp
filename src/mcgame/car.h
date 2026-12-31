// The class name mcCar is in the exe; its bases are known from its constructor and destructor (0x004D1DD0). The member names are ours.
// Only what other files use is declared.
#ifndef MCGAME_CAR_H
#define MCGAME_CAR_H

#include "mcgame/carsim.h"
#include "ph/inst.h"
#include "vehicle/autocar.h"
#include "vehicle/feedback.h"

class lvlTrackManager;
class mcCarPickups;
class mcCarModel;

class mcCar : public phInst, public vehAutoCar {
public:
	vehFeedback *GetFeedback() { return Feedback; }
	vehCarSim *GetSim() const { return (vehCarSim *)Sim; }
	mcCarModel *GetModel() const { return (mcCarModel *)Model; }

	// Takes the car out of the level.
	void Remove();                                       // 0x004D1D80

	int Unknown68;                                       // +0x68
	lvlTrackManager *Tracks;                             // +0x6C
	int Unknown70[2];                                    // +0x70
	mcCarPickups *Pickups;                               // +0x78
	bool Unknown7C;                                      // +0x7C
	bool Unknown7D;                                      // +0x7D
	bool Unknown7E;                                      // +0x7E
	bool Removed;                                        // +0x7F
};

#endif
