// The class name aiTrafficLight and SetAssociatedBanger are from a text in the exe; the other names are ours. Only what other files use
// is declared.
#ifndef MCAI_TRAFFICLIGHT_H
#define MCAI_TRAFFICLIGHT_H

class Vector3;
class mcBanger;

class aiTrafficLight {
public:
	void SetAssociatedBanger(mcBanger *banger);          // 0x004FD560
};

// All the traffic lights of the city.
class aiTrafficLightMgr {
public:
	void Destroy();                                      // 0x004FE010
	aiTrafficLight *FindNearest(const Vector3 &position) const;	// 0x004FD3F0
};

extern aiTrafficLightMgr *TRAFFICLIGHTMGR;               // 0x006968A8

#endif
