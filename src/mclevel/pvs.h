// mcPVS, UpdateCameraPosition and the file name pvs.h are in the messages of the exe. The member names are ours. Only what other files use
// is declared.
#ifndef MCLEVEL_PVS_H
#define MCLEVEL_PVS_H

// Which parts of the city are drawn from where the camera is.
class mcPVS {
public:
	int Unknown0000[3];
	bool Unknown000C;                                    // +0x000C, true from the start of the race on
	char Unknown0010[0x4830];
	float SpeedFactors[8];                               // +0x4840, for each view: 0 to 1, a fast camera sees less far
};

#endif
