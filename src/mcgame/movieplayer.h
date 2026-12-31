// The class name and Play are in a message of the exe, the file name is movieplayer.cpp. The other names are ours.
#ifndef MCGAME_MOVIEPLAYER_H
#define MCGAME_MOVIEPLAYER_H

#include "data/base.h"

class mcMoviePlayer : public datBase {
public:
	static void Create();
	static void Destroy();
	static mcMoviePlayer *Get();

	bool Play(const char *name);
	void Stop();
	void Update();
	void Draw();
	bool IsFinished() { return Finished; }

private:
	char Unknown04[0x18];
	bool Finished;                                       // +0x1C
};

#endif
