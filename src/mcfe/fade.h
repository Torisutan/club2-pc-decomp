// The names of the two times are in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef MCFE_FADE_H
#define MCFE_FADE_H

class datParser;

// How long a fade takes, from the tuning file.
struct mcFeFadeTiming {
	mcFeFadeTiming();                                    // 0x004461D0
	void FileIO(const char *name, datParser &parser);                     // 0x004461E0

	float InitialAnimDelay;                              // +0x00, "InitalAnimDelay" in the file
	float ShowOrHideAnimLength;                          // +0x04
};

// A value that goes from 0 to 1 when something is shown, and back.
struct mcFeFade {
	mcFeFade(const mcFeFadeTiming *timing = 0);          // 0x00446250
	void SetTiming(const mcFeFadeTiming *timing);        // 0x00446280

	float Value;                                         // +0x00
	float Start;                                         // +0x04
	float Duration;                                      // +0x08
	int State;                                           // +0x0C
	const mcFeFadeTiming *Timing;                        // +0x10
	bool SwitchReady;                                    // +0x14, a guess
};

#endif
