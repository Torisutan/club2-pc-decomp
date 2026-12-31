// The code is around 0x005140C0. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_SLIPSTREAM_H
#define MCEFFECTS_SLIPSTREAM_H

// The air behind a fast car, where another car becomes faster.
class mcSlipstreamEffect {
public:
	char Unknown00[0x110];
	float Alpha;                                         // +0x110
	int Unknown114;
	int Unknown118;                                      // +0x118
};

#endif
