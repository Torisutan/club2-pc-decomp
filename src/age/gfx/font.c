// The file name is that of font.obj in the Midtown Madness 2 linker map. For the names see font.h.
#include "gfx/font.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "data/callback.h"
#include "vector/vector4.h"

extern datCallbackArray ResetCallbacks;

gfxFontInfo SYSFONT = { 1, 127, 1, 8, 8, 16, 8, 0 };

static gfxTexture *FontTexture;
static int FontWidth;
static int FontHeight;

// 0x005F9D60
void gfxDrawFont(int x, int y, const char *text, const gfxFontInfo &font, unsigned int color)
{
	gfxDrawFont(Vector4(x, y, 0.0f, 1.0f), text, font, color);
}

// 0x005F9DA0
static void ReleaseFont()
{
	FontTexture->Release();
	FontTexture = 0;
	FontWidth = 0;
	FontHeight = 0;
	gfxImage::FreeFont();
}

// 0x005F9DE0
static void CreateFont()
{
	FontTexture = gfxTexture::Create(gfxImage::GetFont(FontWidth, FontHeight), false);
	FontTexture->SetTexEnv(FontTexture->TexEnv & ~gfxTexEnvSmooth);
	SYSFONT.CellHeight = FontHeight;
	SYSFONT.Width = SYSFONT.CellWidth = FontWidth;
	ResetCallbacks.Add(datCallback(ReleaseFont));
}

// 0x005F9E50
void gfxCreateFont()
{
	if (!FontTexture)
		CreateFont();
}

// 0x005F9E60
void gfxReleaseFont()
{
	if (FontTexture)
		ReleaseFont();
}

// 0x005F9E70
void gfxDrawFont(int x, int y, const char *text, unsigned int color)
{
	if (!FontTexture)
		CreateFont();
	gfxRenderState::SetTexture(FontTexture);
	gfxDrawFont(x, y, text, SYSFONT, color);
	gfxRenderState::SetTexture(0);
}
