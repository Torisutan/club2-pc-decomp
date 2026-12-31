// The file name is bangermgr.cpp. mcBangerManager and Update are in the community list; the other names are ours. Only what other files use is declared.
#ifndef MCBANGER_BANGERMGR_H
#define MCBANGER_BANGERMGR_H

class Matrix34;

// One that belongs to a race, with animations.
class mcRaceBanger {
public:
	void LoadAnimation(int index, const char *name);     // 0x00475D30
	void FUN_00477760();
	void FUN_00474420();
};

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
	void RemoveRaceBangers();                            // 0x004780A0
	void SetNumRaceBangers(int count);                   // 0x00477FD0
	mcRaceBanger *AddRaceBanger(int index, const Matrix34 &matrix, const char *type);	// 0x00479010
};

// How many objects a city has, from its prop file.
void FUN_004785d0(const char *city, int &statics, int &fixed, int &);

#endif
