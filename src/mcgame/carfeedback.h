// The code is around 0x004DEFB0. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARFEEDBACK_H
#define MCGAME_CARFEEDBACK_H

#include "vehicle/feedback.h"

class mcCar;

class mcCarFeedback : public vehFeedback {
public:
	mcCarFeedback();

	void Unknown004069C0(bool);                          // empty, merged by LINK with many others
	void Init(mcCar *car);                               // 0x004DF430

	int Unknown130[11];
};

#endif
