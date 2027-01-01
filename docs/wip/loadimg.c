// gfxLoadTexImage, for src/age/gfx/loadimg.c (it comes after ReadPalette, 0x005F5D90, which is exact there and is static:
// VC7 gives it register arguments because both are in one file). Same size and code as retail; what differs is only the order
// of base and index ([ecx + eax] / [eax + ecx]) in the stores to PaletteData in the TexA8, TexPA4 and TexPA4Alpha cases.
// The first one is in the loop of TexA8. About 20 variants: the order changes with everything that adds or removes a variable
// (i or out for the whole function, level for image in front of PaletteData), but in no way that we can predict. Headers, braces, chained
// assignments and the address form (&p[i * 4]) change nothing.
#include "gfx/loadimg.h"
#include "gfx/image.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"

static const char *TextureFolder = "texture";

// The formats of .tex files. The names are ours.
enum {
	TexPA8 = 1,                  // 256 colours, alpha not used
	TexRGBA5551 = 6,
	TexI8 = 8,
	TexIA44 = 9,
	TexIA88 = 10,
	TexA8 = 11,
	TexPA8Alpha = 14,            // 256 colours with alpha
	TexPA4 = 15,                 // 16 colours, alpha not used
	TexPA4Alpha = 16,            // 16 colours with alpha
	TexRGB888 = 17,
	TexRGBA8888 = 18,
	TexDepth16 = 19,
	TexDepth24 = 20,
	TexDepth32 = 21,
	TexDXT1 = 22,
	TexDXT3 = 24,
	TexDXT5 = 26
};

// The file starts with this. Our names.
struct TexHeader {
	unsigned short Width;
	unsigned short Height;
	unsigned short Type;
	unsigned short Mipmaps;
	unsigned short Unknown08;
	unsigned short TexEnvLow;
	unsigned short TexEnvHigh;
};

// Our name.
static void ReadPalette(Stream *stream, unsigned char *palette, int colors)
{
	for (int i = 0; i < colors; i++) {
		palette[i * 4 + 2] = stream->GetCh();
		palette[i * 4 + 1] = stream->GetCh();
		palette[i * 4] = stream->GetCh();
		palette[i * 4 + 3] = stream->GetCh();
	}
}

// 0x005F5DD0
gfxImage *gfxLoadTexImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "tex", true, true);
	if (!stream)
		return 0;

	gfxImage *image = 0;
	gfxImage *level;
	TexHeader header;
	unsigned char palette[256][4];
	stream->Read(&header, sizeof(header));
	int levels = mipmaps ? header.Mipmaps : 1;

	switch (header.Type) {
	case TexPA8:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 256);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char color = stream->GetCh();
					level->ImageData[out++] = palette[color][0];
					level->ImageData[out++] = palette[color][1];
					level->ImageData[out++] = palette[color][2];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 256);
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexIA88:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::IA88, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char alpha = stream->GetCh();
					unsigned char gray = stream->GetCh();
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = alpha;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexIA44:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::IA44, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char value = stream->GetCh();
					unsigned char gray = value & 15 | value << 4;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = value >> 4 | value & 0xF0;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				unsigned char gray = i & 15 | i << 4;
				image->PaletteData[i * 4 + 2] = gray;
				image->PaletteData[i * 4 + 1] = gray;
				image->PaletteData[i * 4] = gray;
				image->PaletteData[i * 4 + 3] = i >> 4 | i & 0xF0;
			}
			do {
				stream->Read(level->ImageData, level->BytesPerRow * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexI8:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::I8, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char gray = stream->GetCh();
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
					level->ImageData[out++] = gray;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				image->PaletteData[i * 4 + 2] = i;
				image->PaletteData[i * 4 + 1] = i;
				image->PaletteData[i * 4] = i;
				image->PaletteData[i * 4 + 3] = 255;
			}
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexA8:
		if (gfxAllowGrayImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::A8, levels - 1);
			level = image;
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char alpha = stream->GetCh();
					level->ImageData[out++] = 255;
					level->ImageData[out++] = 255;
					level->ImageData[out++] = 255;
					level->ImageData[out++] = alpha;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			for (int i = 0; i < 256; i++) {
				image->PaletteData[i * 4 + 2] = 255;
				image->PaletteData[i * 4 + 1] = 255;
				image->PaletteData[i * 4] = 255;
				image->PaletteData[i * 4 + 3] = i * 255 / 255;
			}
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA8Alpha:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 256);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height; i++) {
					unsigned char color = stream->GetCh();
					level->ImageData[out++] = palette[color][0];
					level->ImageData[out++] = palette[color][1];
					level->ImageData[out++] = palette[color][2];
					level->ImageData[out++] = palette[color][3];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 256);
			do {
				stream->Read(level->ImageData, level->Width * level->Height);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA4:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 16);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height / 2; i++) {
					unsigned char colors = stream->GetCh();
					int index = colors & 15;
					level->ImageData[out++] = palette[index][0];
					level->ImageData[out++] = palette[index][1];
					level->ImageData[out++] = palette[index][2];
					index = colors >> 4;
					level->ImageData[out++] = palette[index][0];
					level->ImageData[out++] = palette[index][1];
					level->ImageData[out++] = palette[index][2];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!gfxAllow4BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			for (int i = 16; i < 256; i++) {
				unsigned char *color = image->PaletteData + i * 4;
				color[0] = 0;
				color[1] = 0;
				color[2] = 0;
				color[3] = 255;
			}
			do {
				int size = level->Width * level->Height;
				unsigned char *dest = level->ImageData;
				for (; size > 1; size -= 2) {
					unsigned char colors = stream->GetCh();
					*dest++ = colors & 15;
					*dest++ = colors >> 4;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA4, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			do {
				stream->Read(level->ImageData, level->Width * level->Height / 2);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexPA4Alpha:
		if (!g_Allow8BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
			level = image;
			ReadPalette(stream, palette[0], 16);
			do {
				int out = 0;
				for (int i = 0; i < level->Width * level->Height / 2; i++) {
					unsigned char colors = stream->GetCh();
					int index = colors & 15;
					level->ImageData[out++] = palette[index][0];
					level->ImageData[out++] = palette[index][1];
					level->ImageData[out++] = palette[index][2];
					level->ImageData[out++] = palette[index][3];
					index = colors >> 4;
					level->ImageData[out++] = palette[index][0];
					level->ImageData[out++] = palette[index][1];
					level->ImageData[out++] = palette[index][2];
					level->ImageData[out++] = palette[index][3];
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else if (!gfxAllow4BitImages) {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA8, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			for (int i = 16; i < 256; i++) {
				unsigned char *color = image->PaletteData + i * 4;
				color[0] = 0;
				color[1] = 0;
				color[2] = 0;
				color[3] = 255;
			}
			do {
				int size = level->Width * level->Height;
				unsigned char *dest = level->ImageData;
				for (; size > 1; size -= 2) {
					unsigned char colors = stream->GetCh();
					*dest++ = colors & 15;
					*dest++ = colors >> 4;
				}
				levels--;
				level = level->Next;
			} while (level && levels);
		} else {
			image = gfxImage::Create(header.Width, header.Height, gfxImage::PA4, levels - 1);
			level = image;
			ReadPalette(stream, image->PaletteData, 16);
			do {
				stream->Read(level->ImageData, level->Width * level->Height / 2);
				levels--;
				level = level->Next;
			} while (level && levels);
		}
		break;
	case TexRGB888: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGB888, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexRGBA8888: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA8888, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexRGBA5551: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::RGBA5551, levels - 1);
		level = image;
		do {
			int size = level->BytesPerRow * level->Height;
			unsigned short *dest = (unsigned short *)level->ImageData;
			for (; size > 0; size -= 2) {
				stream->Read(dest, 2);
				// Red and blue change places.
				unsigned short pixel = *dest;
				*dest++ = pixel >> 10 & 31 | (pixel & 31) << 10 | pixel & 0x83E0;
			}
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth32: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth32, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth24: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth24, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDepth16: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::Depth16, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT1: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT1, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT3: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT3, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	case TexDXT5: {
		image = gfxImage::Create(header.Width, header.Height, gfxImage::DXT5, levels - 1);
		level = image;
		do {
			stream->Read(level->ImageData, level->BytesPerRow * level->Height);
			levels--;
			level = level->Next;
		} while (level && levels);
		break;
	}
	default:
		Errorf("'%s' uses an unsupported .tex type: %d", name, header.Type);
		break;
	}
	stream->Close();

	if (image) {
		image->TexEnv = header.TexEnvHigh << 16 | header.TexEnvLow;
		for (level = image; level; level = level->Next)
			level->TexEnv = image->TexEnv;
	}
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

