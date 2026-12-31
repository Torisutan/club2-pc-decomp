// The options that a save game holds. All names are ours. Only what this part of the game uses is declared.
#ifndef MCGAME_OPTIONS_H
#define MCGAME_OPTIONS_H

#include <wchar.h>

class mcOptionsData {
public:
	mcOptionsData();
	mcOptionsData &Copy(const mcOptionsData &options);

	enum { MaxProfiles = 1, MaxChatTexts = 10 };

	int ControllerConfig[MaxProfiles];                   // +0x00
	int Vibration[MaxProfiles];                          // +0x04
	int CinematicCamera[MaxProfiles];                    // +0x08, not 0 if it is on
	int Mirror[MaxProfiles];                             // +0x0C
	int Camera;                                          // +0x10, for mcCameraChoice. In truth an array like the others.
	int MapRotation[MaxProfiles];                        // +0x14
	int IconTransparency[MaxProfiles];                   // +0x18
	int Speedometer[MaxProfiles];                        // +0x1C
	int Unknown20[2];
	bool Subtitles;                                      // +0x28
	float VolumeSettings[4];                             // +0x2C, as in mcaudio/mcoptions.h
	int Speakers;                                        // +0x3C
	char PlayerName[9];                                  // +0x40
	char ChatTexts[MaxChatTexts][40];                    // +0x49, the messages that are ready to be sent
	char Unknown1D9[0x23];
};

class mcOptions : public mcOptionsData {
public:
	void SetChanged(bool changed);
	void Reset();                                        // 0x0053E8E0
	void UpdateVolumes(bool changed);                    // 0x0053DF40, Volumes from VolumeSettings
	void SetControllerConfig(int profile, int config);   // 0x0053E0B0
	void SetVibration(int profile, int on);              // 0x0053E0D0
	void SetCinematicCamera(int profile, int on);        // 0x0053E0F0
	void SetMirror(int profile, int on);                 // 0x0053E110
	void SetCamera(int profile, int camera);             // 0x0053E130
	void SetMapRotation(int profile, int rotation);      // 0x0053E150
	void SetIconTransparency(int profile, int transparency);	// 0x0053E170
	void SetSpeedometer(int profile, int speedometer);   // 0x0053E190
	void SetSubtitles(bool on);                          // 0x0053E1B0
	void SetChatText(int index, const char *text);       // 0x0053E210
	void SetPlayerName(const char *name);                // 0x0053E010
	void SetUserName(const wchar_t *name);               // 0x0053E070, to log in with
	void SetVolume(int option, float volume);            // 0x0053E1D0, option: EnumOption of mcVolumeGroup

	bool Changed;                                        // +0x1FC, since the last save
	float Volumes[4];                                    // +0x200, as in mcaudio/mcoptions.h
	bool VolumesChanged;                                 // +0x210
	int Unknown214[2];
	int TimeOfDay;                                       // +0x21C, a guess: an index of TimeOfDayNames
};

extern mcOptions Options;

#endif
