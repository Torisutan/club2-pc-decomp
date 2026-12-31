// The vertex colours of a city, all in one vertex buffer. The names are ours.
#ifndef GFX_CPV_H
#define GFX_CPV_H

void gfxCreateCpvBuffer(int size);
void gfxFreeCpvBuffer();

extern int gfxCpvBufferUsed;

#endif
