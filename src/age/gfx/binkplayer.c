// The file name is ours (0x005ECC40 to 0x005ECFFF). For the names see binkplayer.h.
#include "gfx/binkplayer.h"
#include "gfx/bink.h"
#include "gfx/draw.h"
#include "gfx/dx9pipe.h"
#include "gfx/mipchain.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "core/output.h"
#include "data/asset.h"
#include <string.h>

// The Miles driver of the sound library.
extern struct _DIG_DRIVER *SoundDriver;                  // 0x006D0A10

// Play has already shown the first frame.
static bool SkipFrame;                                   // 0x0085832C

// 0x005ECC40
binkPlayer::binkPlayer()
{
	Bink = 0;
	Texture = 0;
	Volume = 1.0f;
}

// 0x005ECC60
int binkPlayer::NextFrame()
{
	if (!Bink || !Texture)
		return STOPPED;
	if (SkipFrame) {
		SkipFrame = false;
		return PLAYING;
	}
	BinkDoFrame(Bink);
	IDirect3DTexture9 *texture = Texture->MipChain->Texture;
	D3DLOCKED_RECT rect;
	if (SUCCEEDED(texture->LockRect(0, &rect, 0, 0))) {
		BinkCopyToBuffer(Bink, rect.pBits, TextureWidth * 4, Bink->Height, 0, 0, BINKSURFACE32);
		texture->UnlockRect(0);
	} else {
		Errorf("gfxMPEG::NextFrame - lock failed");
	}
	BinkNextFrame(Bink);
	while (BinkWait(Bink))
		;
	if (Bink->FrameNum == 1)
		return Loop ? LOOPED : FINISHED;
	return PLAYING;
}

// 0x005ECD30
void binkPlayer::Draw(int x, int y)
{
	if (Texture) {
		gfxRenderState::SetTexture(Texture);
		FUN_005ef720(x, y, x + Bink->Width, y + Bink->Height, 0, 0, Bink->Width, Bink->Height, 0xFFFFFFFF, 0, 0, 0);
	}
}

// 0x005ECD80
int binkPlayer::GetWidth() const
{
	return Bink ? Bink->Width : 0;
}

// 0x005ECD90
int binkPlayer::GetHeight() const
{
	return Bink ? Bink->Height : 0;
}

// 0x005ECDA0
bool binkPlayer::Play(const char *name, bool loop)
{
	char path[256];
	ASSETP->FullPath(path, sizeof(path), name, "");
	char *extension = strstr(path, ".pss");
	if (extension)
		strcpy(extension, ".bik");
	for (char *p = path; *p; p++) {
		if (*p == '/')
			*p = '\\';
	}

	if (SoundDriver)
		BinkSoundUseMiles(SoundDriver);
	HBINK bink = BinkOpen(path, 0);
	if (!bink) {
		Errorf("Couldn't load '%s'", path);
		return false;
	}
	Displayf("binkPlayer::Play - %d audio tracks in file", bink->NumTracks);
	for (int i = 0; i < bink->NumTracks; i++)
		BinkSetVolume(bink, i, (int)(Volume * 32768.0f));

	IDirect3DTexture9 *texture;
	if (SUCCEEDED(gfxCreateTexture(TextureWidth, TextureHeight, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, &texture))) {
		gfxMipChain *mipChain = gfxMipChain::Create(texture, bink->Width, bink->Height, gfxImage::RGB888, 0);
		Texture = gfxTexture::CreateFromMipChain(mipChain, 0);
		mipChain->Release();
		Texture->SetTexEnv(Texture->TexEnv | 0x10001);
		Bink = bink;

		D3DLOCKED_RECT rect;
		if (SUCCEEDED(texture->LockRect(0, &rect, 0, 0))) {
			memset(rect.pBits, 0, rect.Pitch * bink->Height);
			texture->UnlockRect(0);
		}
		SkipFrame = false;
		NextFrame();
		Loop = loop;
		SkipFrame = true;
		return true;
	}
	Errorf("Couldn't create texture????");
	BinkClose(bink);
	return false;
}

// 0x005ECFB0
void binkPlayer::Stop()
{
	if (Bink) {
		BinkClose(Bink);
		Bink = 0;
	}
	if (Texture) {
		Texture->Release();
		Texture = 0;
	}
}

// 0x005ECFF0
binkPlayer::~binkPlayer()
{
	Stop();
}
