// The file name is bangermgr.cpp. mcBangerManager and Update are in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCBANGER_BANGERMGR_H
#define MCBANGER_BANGERMGR_H

// The things in a city that a car can knock over.
class mcBangerManager {
public:
	static void Create();
	static void Destroy();
	static mcBangerManager *Get();

	void Load();
	void Unload();
	void Update();
	void Reset();
};

// How many objects a city has, from its prop file.
void FUN_004785d0(const char *city, int &statics, int &fixed, int &);

#endif
