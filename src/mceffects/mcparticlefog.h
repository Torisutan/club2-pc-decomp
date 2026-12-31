// The file name is mcparticlefog.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_MCPARTICLEFOG_H
#define MCEFFECTS_MCPARTICLEFOG_H

class Vector3;

// Fog over a part of the city. There is a list of all of them.
class mcParticleFog {
public:
	mcParticleFog();                                     // 0x0050A270

	void Init(int, const Vector3 &center, const Vector3 &size, bool);	// 0x00509A00
	void FUN_0050a040();
	static void DestroyAll();                            // 0x00509F10

	char Unknown0000[0x1EB8];
};

#endif
