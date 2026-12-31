// The options that a save game holds. All names are ours. Only what this part of the game uses is declared.
#ifndef MCGAME_OPTIONS_H
#define MCGAME_OPTIONS_H

class mcOptionsData {
public:
	mcOptionsData();
	mcOptionsData &Copy(const mcOptionsData &options);

	enum { MaxProfiles = 2 };

	int ControllerConfig[MaxProfiles];                   // +0x00
	int CinematicCamera[MaxProfiles];                    // +0x08, not 0 if it is on
	int Unknown10[7];
	float VolumeSettings[4];                             // +0x2C, as in mcaudio/mcoptions.h
	int Speakers;                                        // +0x3C
	char PlayerName[9];                                  // +0x40
	int Unknown4C[0x6C];
};

class mcOptions : public mcOptionsData {
public:
	void SetChanged(bool changed);
	void SetControllerConfig(int profile, int config);   // 0x0053E0B0
	void SetCinematicCamera(int profile, int on);        // 0x0053E0F0
	void SetVolume(int option, float volume);            // 0x0053E1D0, option: EnumOption of mcVolumeGroup

	bool Changed;                                        // +0x1FC, since the last save
	float Volumes[4];                                    // +0x200, as in mcaudio/mcoptions.h
	bool VolumesChanged;                                 // +0x210
	int Unknown214[2];
	int TimeOfDay;                                       // +0x21C, a guess: an index of TimeOfDayNames
};

extern mcOptions Options;

#endif
