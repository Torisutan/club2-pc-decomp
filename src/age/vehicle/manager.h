#ifndef VEHICLE_MANAGER_H
#define VEHICLE_MANAGER_H

#include "data/base.h"

class vehAutoCar;

// Updates all vehicles together, if there is one (automgr.c); without it each vehicle updates itself. The names are ours.
class vehManager : public datBase {
public:
	vehManager();
	~vehManager();

	virtual void Add(vehAutoCar *car) {}
	virtual void Remove(vehAutoCar *car) {}
	virtual void Reset() {}
	virtual void Update() {}
	virtual void Virtual14() {}

	static vehManager *GetInstance();

private:
	static vehManager *Instance;
};

#endif
