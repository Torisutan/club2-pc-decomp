// The file name envmap.cpp and the class name are in the exe. The member names are ours. Only what other files use is declared.
#ifndef MCLEVEL_ENVMAP_H
#define MCLEVEL_ENVMAP_H

class Vector3;

// The picture of the surroundings that the cars reflect.
class mcEnvMap {
public:
	char Unknown0000[0x441C];
	const Vector3 *Position;                             // +0x441C, what the distances count from
};

#endif
