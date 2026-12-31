// The file name is ours. FUN_005f9e70 is only known by what it does.
#ifndef GFX_DRAW_H
#define GFX_DRAW_H

// Draws a rectangle of the screen with a rectangle of the texture, both in pixels, or without a texture if there is none. Our name.
void gfxDrawRect(int left, int top, int right, int bottom, int textureLeft, int textureTop, int textureRight, int textureBottom,
	unsigned int color, int, int, float z);

// Writes a text on the screen with the plain font. count: how many characters, or -1.
void FUN_005f9e70(int x, int y, const char *text, int count);

#endif
