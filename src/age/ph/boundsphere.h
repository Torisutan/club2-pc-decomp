// The class name is from OpenMM2 (code/midtown2/phys/phboundsphere.h) and the format of the bound files. Only what other files use is
// declared.
#ifndef PH_BOUNDSPHERE_H
#define PH_BOUNDSPHERE_H

#include "ph/bound.h"

class phBoundSphere : public phBound {
public:
	phBoundSphere(float radius);                         // 0x005A21D0

	int Unknown4C;                                       // +0x4C, the material
};

#endif
