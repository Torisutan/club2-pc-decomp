#include "text/drawbuffer.h"
#include "core/new.h"
#include "vector/vector4.h"
#include <string.h>

void FUN_005ee950(gfxTexture *texture);	// selects the texture
void FUN_005ef900(const Vector4 &position, const txtGlyphRect *rects, const txtGlyphTexels *texels, int count, unsigned int color, bool halfPixel);

// #line gives an allocation its original line number, which the exe holds.

// 0x005E24F0
void txtDrawBuffer::Add(gfxTexture *texture, const txtGlyphRect *rects, const txtGlyphTexels *texels, int count)
{
	txtDrawBatch **link = &First;
	while (*link)
		link = &(*link)->Next;

#line 55
	*link = NEW txtDrawBatch;
	(*link)->Texture = texture;
#line 57
	(*link)->Rects = NEW txtGlyphRect[count];
	memcpy((*link)->Rects, rects, count * sizeof(txtGlyphRect));
	(*link)->Texels = NEW txtGlyphTexels[count];
	memcpy((*link)->Texels, texels, count * sizeof(txtGlyphTexels));
	(*link)->Count = count;
	(*link)->Next = 0;
}

// 0x005E25C0
void txtDrawBuffer::Draw(float x, float y, unsigned int color)
{
	Vector4 position;
	position.x = x - (HalfPixel ? 0.5f : 0.0f);
	position.y = y - (HalfPixel ? 0.5f : 0.0f);
	position.z = 0.0f;
	position.w = 1.0f;
	for (txtDrawBatch *batch = First; batch; batch = batch->Next) {
		FUN_005ee950(batch->Texture);
		FUN_005ef900(position, batch->Rects, batch->Texels, batch->Count, color, HalfPixel);
	}
}

// 0x005E2660
txtDrawBuffer::~txtDrawBuffer()
{
	while (First) {
		txtDrawBatch *next = First->Next;
		delete First;
		First = next;
	}
}
