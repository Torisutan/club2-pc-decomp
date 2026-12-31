// Quads that face the camera, for particles. The file is not known; all names are ours.
#ifndef FX_BILLBOARD_H
#define FX_BILLBOARD_H

void fxBeginBillboards(int count);
void fxEndBillboards();
int fxRoundToShort(float value);
// One quad. tile: which part of the texture. angle: around the line from the camera.
void FUN_0057bf60(int tile, float angle, float x, float y, float z, float width, float height, unsigned int color);
void FUN_0057c200(int index);                            // which table of tiles: 1 for a texture with one tile, a guess

// Gets the axes of the camera, before a view is drawn.
void FUN_0057bca0();

#endif
