// The file name is ambientaudio.c. The names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTAUDIO_H
#define MCAI_AMBIENTAUDIO_H

class Vector3;

// The sounds of the traffic. It exists only while a race with traffic is loaded.
class aiAmbientAudio {
public:
	virtual ~aiAmbientAudio();

	// The traffic has sounds for one listener only: further ones in the same frame are ignored.
	void SetListener(const Vector3 &camera, const Vector3 &position, const Vector3 &velocity);	// 0x004F2C60

	void Reset();                                        // 0x004F2D20

	int NumListeners;                                    // +0x004
};

extern aiAmbientAudio *AMBIENTAUDIO;                     // 0x0069B788

#endif
