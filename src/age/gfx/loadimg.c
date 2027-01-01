// Names: loadimg.obj in the Midtown Madness 2 linker map. The exe has no name for this file.
#include "gfx/loadimg.h"
#include "gfx/image.h"
#include "gfx/texture.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include <string.h>
#include <windows.h>

const char *TextureFolder = "texture";                   // our name; loadbink.c uses it too
gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet) = gfxLoadImageAll;	// 0x006754C4
bool g_Allow8BitImages;                                  // 0x0085B1A8
bool gfxAllow4BitImages;
bool gfxAllowGrayImages;

// 0x005F5710
const char *gfxSetTextureFolder(const char *folder)
{
	const char *old = TextureFolder;
	TextureFolder = folder;
	return old;
}

// The file starts with this. Our names.
struct TargaHeader {
	unsigned char Info[8];
	unsigned short X, Y, Width, Height;
	unsigned char Depth;
	unsigned char Flags;
};

enum { TargaTopDown = 0x20 };

// 0x005F5B50
gfxImage *gfxLoadTargaImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "tga", true, true);
	if (!stream)
		return 0;

	TargaHeader header;
	stream->ReadByte(header.Info, 8);
	stream->ReadShort(&header.X, 4);
	stream->ReadByte(&header.Depth, 2);

	int count = mipmaps && header.Width == header.Height ? 99 : 0;
	gfxImage *image = gfxImage::Create(header.Width, header.Height,
		header.Depth == 32 ? gfxImage::RGBA8888 : header.Depth == 24 ? gfxImage::RGB888 : gfxImage::PA8, count);
	int height = image->Height;
	int stride = image->BytesPerRow;
	unsigned char *dest = image->ImageData;
	if (header.Flags & TargaTopDown) {
		dest += image->BytesPerRow * (height - 1);
		stride = -stride;
	}

	if (header.Depth == 32) {
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
			for (int i = 0; i < image->BytesPerRow; i += 4) {
				unsigned char blue = dest[i], green = dest[i + 1], red = dest[i + 2];
				dest[i] = red;
				dest[i + 1] = green;
				dest[i + 2] = blue;
			}
			dest += stride;
		}
	} else if (header.Depth == 24) {
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
			for (int i = 0; i < image->BytesPerRow; i += 3) {
				unsigned char blue = dest[i], green = dest[i + 1], red = dest[i + 2];
				dest[i] = red;
				dest[i + 1] = green;
				dest[i + 2] = blue;
			}
			dest += stride;
		}
	} else {
		for (int i = 0; i < 256; i++) {
			int blue = stream->GetCh();
			int green = stream->GetCh();
			int red = stream->GetCh();
			unsigned char *entry = image->PaletteData + i * 4;
			entry[0] = red;
			entry[1] = green;
			entry[2] = blue;
			entry[3] = 255;
		}
		for (; height; height--) {
			stream->Read(dest, image->BytesPerRow);
			dest += stride;
		}
	}
	stream->Close();

	if (mipmaps)
		image->GenerateMipmaps();
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

// 0x005F7130
gfxImage *gfxLoadBmpImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "bmp", true, true);
	if (!stream)
		return 0;

	BITMAPFILEHEADER file;
	stream->ReadShort(&file.bfType, 1);
	stream->ReadInt(&file.bfSize, 1);
	stream->ReadShort(&file.bfReserved1, 1);
	stream->ReadShort(&file.bfReserved2, 1);
	stream->ReadInt(&file.bfOffBits, 1);
	if (file.bfType != 0x4D42) {
		Errorf("Bitmap '%s' isn't a valid bitmap: %x != %x.", name, file.bfType, 0x4D42);
		stream->Close();
		return 0;
	}

	BITMAPINFOHEADER info;
	stream->ReadInt(&info.biSize, 1);
	stream->ReadInt(&info.biWidth, 1);
	stream->ReadInt(&info.biHeight, 1);
	stream->ReadShort(&info.biPlanes, 1);
	stream->ReadShort(&info.biBitCount, 1);
	stream->ReadInt(&info.biCompression, 1);
	stream->ReadInt(&info.biSizeImage, 1);
	stream->ReadInt(&info.biXPelsPerMeter, 1);
	stream->ReadInt(&info.biYPelsPerMeter, 1);
	stream->ReadInt(&info.biClrUsed, 1);
	stream->ReadInt(&info.biClrImportant, 1);

	int entrySize = 4;
	if (info.biSize == sizeof(BITMAPCOREHEADER)) {
		BITMAPCOREHEADER core = *(BITMAPCOREHEADER *)&info;
		info.biWidth = core.bcWidth;
		info.biHeight = core.bcHeight;
		info.biBitCount = core.bcBitCount;
		entrySize = 3;
	}
	if (info.biWidth & 1)
		info.biWidth++;

	if (info.biBitCount != 8 && info.biBitCount != 24) {
		Errorf("Bitmap '%s' isn't 8bpp or 24bpp", name);
		stream->Close();
		return 0;
	}
	if (info.biCompression != BI_RGB) {
		Errorf("Don't support compression on bitmap '%s'", name);
		stream->Close();
		return 0;
	}

	gfxImage *image = gfxImage::Create(info.biWidth, info.biHeight, info.biBitCount == 8 ? gfxImage::PA8 : gfxImage::RGB888, 0);
	if (info.biBitCount == 8) {
		for (int i = 0; i < 256 * 4; i += 4) {
			unsigned char entry[4];
			stream->ReadByte(entry, entrySize);
			image->PaletteData[i] = entry[2];
			image->PaletteData[i + 1] = entry[1];
			image->PaletteData[i + 2] = entry[0];
			image->PaletteData[i + 3] = 255;
		}
		stream->Seek(file.bfOffBits);
		unsigned char *dest = image->ImageData;
		for (int j = image->Height; j; j--) {
			stream->ReadByte(dest, image->Width);
			dest += image->BytesPerRow;
		}
	} else {
		stream->Seek(file.bfOffBits);
		unsigned char *row = image->ImageData;
		for (int i = image->Height; i; i--) {
			unsigned char *dest = row;
			for (int j = image->Width; j; j--) {
				dest[2] = stream->FastGetCh();
				dest[1] = stream->FastGetCh();
				dest[0] = stream->FastGetCh();
				dest += 3;
			}
			row += image->BytesPerRow;
		}
	}
	stream->Close();

	if (mipmaps)
		image->GenerateMipmaps();
	image->SetOrder(gfxImage::BottomUp, true);
	return image;
}

// 0x005F7490
gfxImage *gfxLoadSprImage(const char *name, bool mipmaps)
{
	Stream *stream = ASSETP->Open(TextureFolder, name, "spr", true, true);
	if (stream) {
		if (stream->GetCh() == 'S' && stream->GetCh() == 'P' && stream->GetCh() == 'R') {
			unsigned short version, width, height, colors;
			stream->ReadShort(&version, 1);
			stream->ReadShort(&width, 1);
			stream->ReadShort(&height, 1);
			gfxImage *image = gfxImage::Create(width, height, gfxImage::PA8, 0);
			stream->ReadShort(&colors, 1);
			for (int i = 0; i < 256 * 4; i += 4) {
				unsigned char entry[3];
				stream->ReadByte(entry, 3);
				image->PaletteData[i] = entry[0];
				image->PaletteData[i + 1] = entry[1];
				image->PaletteData[i + 2] = entry[2];
				image->PaletteData[i + 3] = 255;
			}
			stream->ReadByte(image->ImageData, width * height);
			if (!g_Allow8BitImages)
				image->Reformat(gfxImage::RGB888, false);
			stream->Close();
			if (mipmaps)
				image->GenerateMipmaps();
			return image;
		}
		stream->Close();
	}
	return 0;
}

// 0x005F75E0
gfxImage *gfxLoadImageAll(const char *name, bool mipmaps, bool quiet)
{
	gfxImage *image;
	const char *extension = strrchr(name, '.');
	if (!extension || !stricmp(extension, ".tex")) {
		image = gfxLoadTexImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!extension || !stricmp(extension, ".tga")) {
		image = gfxLoadTargaImage(name, mipmaps);
		if (image)
			return image;
	}
	if (extension && !stricmp(extension, ".ipu")) {
		char targa[256];
		strcpy(targa, name);
		strcpy(strrchr(targa, '.'), ".tga");
		image = gfxLoadTargaImage(targa, mipmaps);
		if (image)
			return image;
	}
	if (!extension || !stricmp(extension, ".bmp")) {
		image = gfxLoadBmpImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!extension || !stricmp(extension, ".spr")) {
		image = gfxLoadSprImage(name, mipmaps);
		if (image)
			return image;
	}
	if (!quiet)
		Warningf("Texture '%s' not found.", name);
	return 0;
}
