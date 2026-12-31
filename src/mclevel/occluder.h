// mcOccluderSystem::LoadDataset is in a message of the exe, the other names are ours. Only what other files use is declared.
#ifndef MCLEVEL_OCCLUDER_H
#define MCLEVEL_OCCLUDER_H

// The big things in a city that hide what is behind them.
class mcOccluderSystem {
public:
	mcOccluderSystem();

	void Destroy();                                      // 0x00520040, deletes this
	void SetView(int view);                              // 0x005D8860, merged by LINK with sndSfx::SetVoice
	void Update(const Vector3 &position, const Vector3 &direction, int view, const Matrix34 &camera);	// 0x0051FCC0
	bool LoadDataset(const char *city, const char *path);

	int Unknown0000[2];
	bool Unknown0008;
	bool Loaded;                                         // +0x0009
	char Unknown000C[0x1480];
	int Version;                                         // +0x148C
	char Unknown1490[0x88];
};

extern mcOccluderSystem *OCCLUDERS;

#endif
