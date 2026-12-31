// The file name is forcefield.cpp. The names are ours. Only what other files use is declared.
#ifndef MCBANGER_FORCEFIELD_H
#define MCBANGER_FORCEFIELD_H

class mcForceFieldMgr {
public:
	static void Create();
	static void Destroy();
	static mcForceFieldMgr *Get();

	void Unload();

	void Update();
	void Reset();
};

#endif
