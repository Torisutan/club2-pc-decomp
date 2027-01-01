// Function of src/age/gfx/gettex.c that is not exact yet.

// 5 lines differ: retail does not expand image->Release(), as if one more condition were around it. A second test of texture
// around the loading (if (!texture) if (!texture)) leaves no code and makes it exact, but nothing says what the original had there.
// The size 132 of key comes from the stack frame (gfxGetTextureMovie has such a name too); the last if (!texture) texture = 0 is in the exe.
extern int CurrentHeap;
extern gfxImage *(*gfxLoadImage)(const char *name, bool mipmaps, bool quiet);
gfxTexture *gfxLoadPalettizedTexture(const char *name, bool mipmaps, bool quiet);

// Round 8 (4 variants): a small inline around the release gives the same 5 lines; the whole loading in an inline is too large and gets called.
// 0x005EED10
gfxTexture *gfxGetTexture(const char *name, bool mipmaps, bool quiet)
{
	gfxTexture *texture = 0;
	texture = (gfxTexture *)FUN_00614ef0(name, MAKE_MAGIC('T', 'E', 'X', '0'));
	if (texture)
		return texture;

	int heap = CurrentHeap;
	CurrentHeap = gfxImageHeap;
	char file[128];
	char key[132];
	FUN_006149c0(file, name);
	strcpy(key, file);
	if (!gfxNoTexHash && TexHash.Access(key, (const void **)&texture)) {
		if (texture)
			texture->AddRef();
		CurrentHeap = heap;
		return texture;
	}

	texture = gfxLoadPalettizedTexture(file, mipmaps, true);
	if (!texture) {
		EnterStringHeap();
		gfxImage *image = gfxLoadImage(file, mipmaps, quiet);
		LeaveStringHeap();
		if (image) {
			if (!image->Next)
				mipmaps = false;
			EnterStringHeap();
			image = gfxPrepareImage(image, file, mipmaps);
			LeaveStringHeap();
			texture = gfxTexture::Create(image, mipmaps);
			if (texture)
				texture->SetName(key);
			EnterStringHeap();
			image->Release();
			LeaveStringHeap();
		}
		if (!texture)
			texture = 0;
	}
	if (!gfxNoTexHash)
		TexHash.Insert(key, texture);
	CurrentHeap = heap;
	return texture;
}
