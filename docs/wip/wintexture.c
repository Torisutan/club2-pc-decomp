// Functions of src/age/gfx/wintexture.c that are not exact yet.

// 18 lines differ, only registers: retail keeps resource in edi, not ebx. Depends on datResource::Translate (data/resource.h).
// 0x005F9EF0
gfxTexture::gfxTexture(datResource &resource)
{
	Name = 0;
	RefCount = 1000000000;                               // never freed
	Next = 0;
	MipChain = (gfxMipChain *)resource.Translate((int)MipChain, MAKE_MAGIC('M', 'I', 'P', '0'));
	if (Palette)
		Palette = (gfxTexturePalette *)resource.Translate((int)Palette, MAKE_MAGIC('P', 'A', 'L', '0'));
}

// 3 lines differ: retail has the 0x40000 in a block of its own after a jmp, ours loads it before the last test. The same in Create. 10
// variants.
// 0x005F9FA0
gfxTexture *gfxTexture::CreateFromMipChain(gfxMipChain *mipChain, gfxTexturePalette *palette)
{
#line 150
	gfxTexture *texture = NEW gfxTexture(mipChain);
	texture->Width = mipChain->Width;
	texture->Height = mipChain->Height;
	int type = mipChain->Type;
	unsigned int texEnv;
	if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551 || type == gfxImage::PA4 || type == gfxImage::PA8)
		texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
	else
		texEnv = gfxTexEnvSmooth;
	texture->TexEnv = texEnv;
	if (mipChain->Mipmaps && gfxUseMipmaps)
		texture->TexEnv |= gfxTexEnvMipmaps;
	if (palette) {
		texture->Palette = palette;
		palette->AddRef();
	}
	return texture;
}

// 3 lines differ, see CreateFromMipChain. 10 variants.
// 0x005FA140
gfxTexture *gfxTexture::Create(int width, int height, gfxImage::gfxImageFormat type, int mipmaps)
{
	mipmaps = Min(mipmaps, gfxLastMipmap);
	gfxMipChain *mipChain = gfxMipChain::Create(width, height, type, mipmaps);
	if (mipChain) {
#line 112
		gfxTexture *texture = NEW gfxTexture(mipChain);
		texture->Width = width;
		texture->Height = height;
		unsigned int texEnv;
		if (type == gfxImage::RGBA8888 || type == gfxImage::RGBA5551 || type == gfxImage::PA4 || type == gfxImage::PA8 || type == gfxImage::IA44
			|| type == gfxImage::IA88 || type == gfxImage::A8)
			texEnv = gfxTexEnvSmooth | gfxTexEnvAlpha;
		else
			texEnv = gfxTexEnvSmooth;
		texture->TexEnv = texEnv;
		if (mipmaps && gfxUseMipmaps)
			texture->TexEnv |= gfxTexEnvMipmaps;
		if (type == gfxImage::PA4 || type == gfxImage::PA8)
			texture->Palette = gfxTexturePalette::Create(32, type == gfxImage::PA8 ? 256 : 16);
		mipChain->Release();
		return texture;
	}
	return 0;
}

// Only registers differ: retail has image in edi and texture in esi, the reverse of ours. That may come from Create above it, which is
// not exact. 10 variants.
// 0x005FA250
gfxTexture *gfxTexture::Create(gfxImage *image, bool mipmaps)
{
	int count = 0;
	if (mipmaps) {
		for (gfxImage *next = image->Next; next; next = next->Next)
			count++;
	}
	gfxTexture *texture = Create(image->GetWidth(), image->GetHeight(), (gfxImage::gfxImageFormat)image->Type, count);
	if (texture) {
		texture->Load(image);
		texture->SetTexEnv(texture->TexEnv | image->GetTexEnv());
	}
	return texture;
}
