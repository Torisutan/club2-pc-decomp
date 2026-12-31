// The code is around 0x005140C0. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_SLIPSTREAM_H
#define MCEFFECTS_SLIPSTREAM_H

class datParser;
class vehCarSim;

// The air behind a fast car, where another car becomes faster.
class mcSlipstreamEffect {
public:
	mcSlipstreamEffect();                                // 0x00514780
	~mcSlipstreamEffect();                               // 0x00513F10

	void Init(vehCarSim *carSim);                        // 0x00513FC0
	void LoadModels(const char *carName);                // 0x00514810
	void Reset();                                        // 0x00513FA0
	void Update(mcSlipstreamEffect *effect);             // 0x00514960, the parameter is that of the first player, or 0
	void FileIO(datParser &parser);                      // 0x00513F50
	void SetAlpha(float alpha);                          // 0x005140C0

	char Unknown00[0x110];
	float Alpha;                                         // +0x110, 0 to 1
	vehCarSim *CarSim;                                   // +0x114
	int Unknown118;                                      // +0x118
	char Unknown11C[0xC64];
};

#endif
