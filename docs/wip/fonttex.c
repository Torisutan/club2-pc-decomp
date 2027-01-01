// Not exact yet, from src/age/text/fonttex.c.
#include "text/fonttex.h"
#include "text/drawbuffer.h"
#include "text/format.h"
#include "core/output.h"
#include "data/resource.h"
#include "gfx/dx9pipe.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"
#include <malloc.h>
#include <string.h>

// One register differs: in the first loop retail has the slot of the resource file in ecx, this has it in edx.
// 0x005E0EA0
txtFontTex::txtFontTex(datResource &resource)
{
	RefCount = 10000000;
	int i;
	for (i = 0; i < NumTextures; i++)
		resource.PlaceReference(Textures[i], MAKE_MAGIC('T', 'E', 'X', '0'));
	for (i = 0; i < NumTextures; i++)
		resource.PlaceReference(ShadowTextures[i], MAKE_MAGIC('T', 'E', 'X', '0'));
	resource.Place(Glyphs);
	resource.Place(Name);
}

// Whole, 1,190 instead of 1,193 instructions. Open: registers and stack places. In the drawing loop retail keeps "used" in edi and "batch" in
// memory, here it is the other way round; the width of fixed characters as a float is on the stack twice. 9 variants.
// Our names.
static const float TextOffsetX = 0.499f;
static const float TextOffsetY = 0.499f;
int txtFontTex::MissingMode;
int DefaultChar = '?';                                     // 0x006745A8, our name

// 0x005DF5E0
void txtFontTex::Draw(float x, float y, const wchar_t *text, float scaleX, float scaleY, txtFormat *format, bool measureOnly, txtDrawBuffer *buffer)
{
	if (!HalfPixel && !buffer) {
		gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	}
	if (buffer)
		buffer->HalfPixel = HalfPixel;

	Vector4 position;
	position.x = x - (HalfPixel ? 0.5f : 0.0f);
	position.y = y - (HalfPixel ? 0.5f : 0.0f);
	position.z = 0.0f;
	position.w = 1.0f;
	unsigned int color = format ? format->Color : 0xffffffff;
	short first = 0;
	short count = wcslen(text);
	bool fixedWidth = false;
	short fixedSize = MaxWidth;
	if (format) {
		first = (unsigned short)format->First;
		short last = Min(format->Last, count - 1);
		if (last < first)
			return;
		fixedWidth = (format->Flags & txtFormat::FIXED_WIDTH) != 0;
		count = last - first + 1;
		if (format->FixedWidth)
			fixedSize = format->FixedWidth;
	}

	// The glyph and the texture of each character.
	short *glyphs = (short *)_alloca(count * sizeof(short));
	char *textures = (char *)_alloca(count);
	short i;
	for (i = 0; i < count; i++) {
		wchar_t c = text[first + i];
		glyphs[i] = -1;
		textures[i] = -1;
		if (c == '\n' || c == '\r' || c == '\b' || c == ' ' || c == 0xa0)
			continue;
		if (c < 256 && LastAscii > 0) {
			unsigned short index = AsciiGlyphs[c];
			if (Glyphs[index].Code == c) {
				glyphs[i] = index;
				for (char j = 0; j < NumTextures; j++)
					if (index < GlyphEnd[j]) {
						textures[i] = j;
						break;
					}
			}
		} else {
			unsigned short low = LastAscii;
			unsigned short high = NumGlyphs - 1;
			if (Glyphs[low].Code <= c && Glyphs[high].Code >= c) {
				while (low <= high) {
					unsigned short middle = ((high - low) >> 1) + low;
					int code = Glyphs[middle].Code;
					if (code < c) {
						low = middle + 1;
						if (low >= NumGlyphs)
							break;
					} else if (code > c) {
						high = middle - 1;
						if (high == 0xffff)
							break;
					} else {
						glyphs[i] = middle;
						for (char j = 0; j < NumTextures; j++)
							if (middle < GlyphEnd[j]) {
								textures[i] = j;
								break;
							}
						break;
					}
				}
			}
		}
		if (glyphs[i] == -1) {
			static char quoted[] = "'?'";
			const char *name;
			if (c > ' ' && c < 256) {
				quoted[1] = (char)c;
				name = quoted;
			} else
				name = "???";
			switch (MissingMode) {
			case 1:
			case 3:
				Warningf("Missing %s char 0x%04X (%d) in %s", name, c, c, Name);
				break;
			case 4:
				Quitf("Missing %s char 0x%04X (%d) in %s", name, c, c, Name);
				break;
			}
			if (MissingMode == 2 || MissingMode == 3) {
				wchar_t other = DefaultChar;
				if (LastAscii > 0) {
					unsigned short index = AsciiGlyphs[other];
					if (Glyphs[index].Code == other) {
						glyphs[i] = index;
						for (char j = 0; j < NumTextures; j++)
							if (index < GlyphEnd[j]) {
								textures[i] = j;
								break;
							}
					}
				}
			}
		}
	}

	// The place of each character, and the lines.
	struct Place {
		short X, Y;
	};
	float cursorX = TextOffsetX;
	float cursorY = TextOffsetY;
	Place *places = (Place *)_alloca(count * sizeof(Place));
	float fixedAdvance = fixedSize;
	short lineStarts[32];
	float lineY[32];
	lineY[0] = TextOffsetY;
	memset(lineStarts, 0, sizeof(lineStarts));
	memset(places, 0, count * sizeof(Place));
	short lastSpace = -1;
	short numLines = 1;
	if (format) {
		if (format->Flags & txtFormat::WORD_WRAP && (format->X < format->Left || format->X > format->Right))
			cursorX = format->Left + TextOffsetX;
		else
			cursorX = format->X + TextOffsetX;
		cursorY = format->Y + TextOffsetY;
		scaleX *= format->ScaleX;
		scaleY *= format->ScaleY;
	}
	for (i = 0; i < count; i++) {
		wchar_t c = text[first + i];
		if (glyphs[i] < 0) {
			if (c == '\n') {
				cursorX = format ? format->Left + TextOffsetX : TextOffsetX;
				cursorY += LineHeight;
				lineStarts[numLines] = i + 1;
				lineY[numLines] = cursorY;
				numLines++;
				lastSpace = -1;
			} else if (c == ' ') {
				cursorX += fixedWidth ? fixedSize : SpaceWidth;
				lastSpace = i;
			} else if (c == '\b')
				cursorX -= (fixedWidth ? fixedSize : SpaceWidth) / 4;
			else
				cursorX += fixedWidth ? fixedSize : SpaceWidth;
		} else {
			const txtGlyph &glyph = Glyphs[glyphs[i]];
			if (!fixedWidth) {
				float left = cursorX * scaleX;
				float top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
				float width = glyph.Width * scaleX;
				float height = glyph.Height * scaleY;
				if (format) {
					if (format->Flags & txtFormat::WORD_WRAP && left + width >= format->Right) {
						if (lastSpace >= 0) {
							i = lastSpace;
							cursorX = format->Left + TextOffsetX;
							cursorY += LineHeight;
							lineStarts[numLines] = lastSpace + 1;
							lineY[numLines] = cursorY;
							numLines++;
							lastSpace = -1;
							glyphs[i] = -1;
							continue;
						}
						Warningf("txtFontTex::Draw() - not enough room for word wrapping");
						cursorX = format->Left + TextOffsetX;
						cursorY += LineHeight;
						lineStarts[numLines] = i;
						lineY[numLines] = cursorY;
						numLines++;
						lastSpace = -1;
						left = cursorX * scaleX;
						top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
					}
					if (!(format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) && (left + width >= format->Right || top + height >= format->Bottom
						|| left < format->Left || format->Top > top))
						glyphs[i] = -1;
				}
				places[i].X = (short)(left * 16.0f);
				places[i].Y = (short)(top * 16.0f);
				cursorX += glyph.Spacing + Spacing + glyph.Width;
			} else {
				float border = (fixedSize - glyph.Spacing - glyph.Width) * 0.5f;
				float left = (border + cursorX) * scaleX;
				float top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
				float width = glyph.Width * scaleX;
				float height = glyph.Height * scaleY;
				if (format) {
					if (format->Flags & txtFormat::WORD_WRAP && left + width >= format->Right) {
						if (lastSpace >= 0) {
							i = lastSpace;
							cursorX = format->Left + TextOffsetX;
							cursorY += LineHeight;
							lineStarts[numLines] = lastSpace + 1;
							lineY[numLines] = cursorY;
							numLines++;
							lastSpace = -1;
							glyphs[i] = -1;
							continue;
						}
						Warningf("txtFontTex::Draw() - not enough room for word wrapping");
						cursorX = format->Left + TextOffsetX;
						cursorY += LineHeight;
						lineStarts[numLines] = i;
						lineY[numLines] = cursorY;
						numLines++;
						lastSpace = -1;
						left = (border + cursorX) * scaleX;
						top = (OffsetY + (float)glyph.OffsetY + cursorY) * scaleY;
					}
					if (!(format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) && (left + width >= format->Right || top + height >= format->Bottom
						|| left - border * scaleX < format->Left || format->Top > top))
						glyphs[i] = -1;
				}
				places[i].X = (short)(left * 16.0f);
				places[i].Y = (short)(top * 16.0f);
				cursorX += fixedAdvance;
			}
		}
	}
	lineStarts[numLines] = count;

	if (format) {
		if (format->Flags & (txtFormat::CENTER | txtFormat::RIGHT)) {
			for (i = 0; i < numLines; i++) {
				short start = lineStarts[i];
				short end = lineStarts[i + 1] - 1;
				short right = 0;
				short j;
				if (end >= 0) {
					for (j = end; j >= start; j--)
						if (glyphs[j] >= 0) {
							if (fixedWidth)
								right = (short)((places[j].X >> 4) + fixedAdvance * scaleX);
							else {
								const txtGlyph &glyph = Glyphs[glyphs[j]];
								right = (short)((places[j].X >> 4) + (glyph.Spacing + glyph.Width) * scaleX);
							}
							break;
						}
					short offset = 0;
					if (format->Flags & txtFormat::RIGHT)
						offset = (format->Right - right) << 4;
					else if (format->Flags & txtFormat::CENTER)
						offset = (format->Right - right) << 3;
					for (j = start; j <= end; j++)
						places[j].X += offset;
				}
			}
		}
		format->Width = 0;
		format->Height = 0;
		short lastLine = -1;
		for (i = 0; i < numLines; i++) {
			short start = lineStarts[i];
			short end = lineStarts[i + 1] - 1;
			short right = 0;
			if (start <= end && end >= 0) {
				lastLine = i;
				for (short j = end; j >= start; j--)
					if (glyphs[j] >= 0) {
						const txtGlyph &glyph = Glyphs[glyphs[j]];
						right = (short)((places[j].X >> 4) + (glyph.Spacing + glyph.Width) * scaleX + 1.0f);
						break;
					}
				if (right > format->Width)
					format->Width = right;
			}
		}
		format->Height = (int)((Unknown1FC + lineY[lastLine] + OffsetY + 1.0f) * scaleY);
	}

	if (measureOnly)
		return;
	int numPasses = 1;
	if (Unknown204 || Unknown200 || Unknown208 || Unknown20C)
		numPasses = 2;
	for (short pass = 0; pass < numPasses; pass++)
		for (short texture = 0; texture < NumTextures; texture++) {
			short start = 0;
			while (start < count) {
				txtGlyphRect rects[128];
				txtGlyphTexels texels[128];
				short used = 0;
				short batch = count - start;
				if (batch > 128)
					batch = 128;
				for (i = 0; i < batch; i++) {
					short index = glyphs[start + i];
					if (index >= 0 && textures[start + i] == texture) {
						const txtGlyph &glyph = Glyphs[index];
						rects[used].X = places[start + i].X;
						rects[used].Y = places[start + i].Y;
						rects[used].Width = (short)(glyph.Width * scaleX * 16.0f);
						rects[used].Height = (short)(glyph.Height * scaleY * 16.0f);
						texels[used].X = glyph.X;
						texels[used].Y = glyph.Y;
						texels[used].Width = glyph.Width;
						texels[used].Height = glyph.Height;
						used++;
					}
				}
				if (used > 0) {
					gfxTexture *image = numPasses != 1 && pass != 1 ? ShadowTextures[texture] : Textures[texture];
					if (buffer)
						buffer->Add(image, rects, texels, used);
					else {
						gfxRenderState::SetTexture(image);
						if (format && format->BlendSet != 4)
							gfxRenderState::SetTexOp(0, format->BlendSet);
						gfxPipeline::BlitText(position, &rects[0].X, &texels[0].X, used, color, HalfPixel);
					}
				}
				start += batch;
			}
		}

	if (format) {
		if (format->Flags & txtFormat::NEW_LINE) {
			format->X = 0;
			format->Y = (int)cursorY + LineHeight;
		} else {
			format->X = (int)cursorX;
			format->Y = (int)cursorY;
		}
	}
	if (!HalfPixel && !buffer) {
		gfxSetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
		gfxSetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
		gfxSetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_POINT);
	}
}
