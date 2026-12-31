// The class name is in the exe. The file name and the other names are ours. Only what other files use is declared.
#ifndef UI_WINDOWEDRENDERING_H
#define UI_WINDOWEDRENDERING_H

#include "ui/master.h"

// Draws its widgets into a texture and the texture into a part of the screen.
class uiWindowedRendering : public uiMaster {
public:
	virtual const char *GetClassName() { return "uiWindowedRendering"; }
	virtual bool IsClass(const char *name) { if (!strcmp("uiWindowedRendering", name)) return true; return uiMaster::IsClass(name); }

	void SetPosition(int x, int y);                      // 0x004602E0
	void SetSize(int width, int height);                 // 0x00460300, on the screen
	void SetTextureSize(int width, int height);          // 0x00460320

private:
	int X;                                               // +0x70
	int Y;                                               // +0x74
	int Width;                                           // +0x78
	int Height;                                          // +0x7C
	int TextureWidth;                                    // +0x80
	int TextureHeight;                                   // +0x84
};

#endif
