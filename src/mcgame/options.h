// The options that a save game holds. All names are ours. Only what this part of the game uses is declared.
#ifndef MCGAME_OPTIONS_H
#define MCGAME_OPTIONS_H

class mcOptionsData {
public:
	mcOptionsData();
	mcOptionsData &Copy(const mcOptionsData &options);

	char Unknown00[0x40];
	char PlayerName[9];                                  // +0x40
	int Unknown4C[0x6C];
};

class mcOptions : public mcOptionsData {
public:
	void SetChanged(bool changed);

	bool Changed;                                        // +0x1FC, since the last save
	float Volumes[4];                                    // +0x200, as in mcaudio/mcoptions.h
	bool VolumesChanged;                                 // +0x210
	int Unknown214[2];
	int TimeOfDay;                                       // +0x21C, a guess: an index of TimeOfDayNames
};

extern mcOptions Options;

#endif
