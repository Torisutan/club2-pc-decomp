// The file name is skyhat.cpp. The names are ours, except m_clearColor and the others that FileIO writes. Only what other files use is
// declared.
#ifndef MCLEVEL_SKYHAT_H
#define MCLEVEL_SKYHAT_H

#include "vector/vector3.h"

// The sky, with its clouds and lightning. It is a parFileIO; what its constructor does is not known yet.
class mcSkyhat {
public:
	void GetClearColor(Vector3 &color) const;            // 0x00520F00, brighter while there is lightning

	char Unknown00[0xCC];
	Vector3 ClearColor;                                  // +0xCC, m_clearColor
	int Unknown0D8;
	bool Lightning;                                      // +0xDC
};

#endif
