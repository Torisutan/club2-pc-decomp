#ifndef DATA_REPLAY_H
#define DATA_REPLAY_H

class datReplay {
public:
	static int GetInt();
	static void RecordInt(int value);

	static void *File;
	static bool Playback;
};

#endif
