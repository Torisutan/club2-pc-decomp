// The file name is mcshadow.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_MCSHADOW_H
#define MCEFFECTS_MCSHADOW_H

class crSkeleton;

// The shadow of a car and of who rides on it.
class mcCarShadow {
public:
	int Unknown00;
	const crSkeleton *Rider;                             // +0x04
	int Unknown08[3];
};

#endif
