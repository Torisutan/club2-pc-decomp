// The file name is ours. These two functions are only known by what they do.
#ifndef GFX_DRAW_H
#define GFX_DRAW_H

class gfxTexture;

// Sets the texture to draw with.
void FUN_005ee950(gfxTexture *texture);

// Draws a rectangle of the screen with a rectangle of the texture, both in pixels. The meaning of the last three is not known.
void FUN_005ef720(int left, int top, int right, int bottom, int textureLeft, int textureBottom, int textureRight, int textureTop,
	unsigned int color, int unknown1, int unknown2, int unknown3);

#endif
