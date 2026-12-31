// Names: binkPlayer::Play and gfxMPEG::NextFrame are in messages of the exe. The class seems to have been called gfxMPEG on another
// console. The file name and the other names are ours.
#ifndef GFX_BINKPLAYER_H
#define GFX_BINKPLAYER_H

class gfxTexture;
struct BINK;

// Plays a Bink movie into a texture.
class binkPlayer {
public:
	enum Status { STOPPED, PLAYING, LOOPED, FINISHED };

	binkPlayer();
	~binkPlayer();

	bool Play(const char *name, bool loop);
	void Stop();
	int NextFrame();
	void Draw(int x, int y);
	int GetWidth() const;
	int GetHeight() const;

private:
	enum { TextureWidth = 1024, TextureHeight = 512 };

	BINK *Bink;                                          // +0x00
	gfxTexture *Texture;                                 // +0x04
	float Volume;                                        // +0x08
	bool Loop;                                           // +0x0C
};

#endif
