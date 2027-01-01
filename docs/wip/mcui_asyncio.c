// Not exact. LoadColors: retail has the block for a texture that is known already behind the end of the function, here it stands in the loop. Registers follow from
// that. GetTexture: the same code, but the copies of the epilogue stand in another order. The rest of the file is in src/mcui/asyncio.c.
#include "mcui/asyncio.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/resource.h"
#include "data/shiplist.h"
#include "data/timer.h"
#include "gfx/fvf.h"
#include "gfx/model.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"
#include "mcgame/mcresource.h"
#include "zipfile/zipfile.h"

// 0x004552B0, 513 bytes (our names): the same instructions (181), but the exe has the block of a known texture behind the end of the function, ours at the
// end of the loop; registers of the last third follow from it. Dist 58, 22 with registers masked.
// 11 variants: no flag, a flag (found or the opposite), a pointer as flag, the assignment in the search loop, continue or nested conditions.
// Only a flag removes the second test of known; else instead of continue puts the color loop right behind the search.
// 0x004552B0
void mcVehicleResource::LoadColors(bool fromResource)
{
	gfxShader **shaders = Models.Body->Shaders;
	for (int i = 0; i < Models.Body->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		if (!texture)
			continue;
		const char *name = 0;
		if (fromResource) {
			int magic;
			name = Names ? Names->FUN_00614f60(texture, &magic) : FUN_00615130(texture, &magic);
		}
		if (!name)
			name = texture->Name;
		if (!name)
			continue;
		unsigned char known;
		bool found = false;
		for (known = 0; known < TextureCount; known++) {
			if (!strcmp(TextureNames[known], name)) {
				found = true;
				break;
			}
		}
		if (!found) {
			unsigned char color;
			for (color = 0; color < MaxColors; color++) {
				char file[256];
				formatf(file, sizeof(file), "%s-%c", name, 'a' + color);
				if (Names) {
					if (Names->FUN_00614e80(file, MAKE_MAGIC('P', 'A', 'L', '0')))
						Textures[TextureCount][color] = gfxLoadPalettizedTexture(file, true, true);
					else
						Textures[TextureCount][color] = 0;
				} else {
					Textures[TextureCount][color] = gfxGetTexture(file, true, true);
				}
				if (!Textures[TextureCount][color])
					break;
				Textures[TextureCount][color]->Unknown00 = TextureCount + 1;
			}
			if (color > 0) {
				OldTextures[TextureCount] = shaders[i]->Texture0;
				formatf(TextureNames[TextureCount], MaxNameLength, "%s", name);
				ColorCount = color;
				if (shaders[i]->Texture0)
					shaders[i]->Texture0 = Textures[TextureCount][0];
				TextureCount++;
			}
		} else {
			shaders[i]->Texture0 = Textures[Textures[known][0]->Unknown00 - 1][0];
		}
	}
}

// Round 9: 10 more variants (return 0 after each Load or SetTexture, without the inner return, else if, conditions nested or the other way round):
// the order of the blocks at the end and the registers that follow from it stay (0 lines with registers masked).
// 0x004563E0
gfxTexture *mcUiAsyncIo::GetTexture(const char *name)
{
	formatf(Key->Name, mcTextureResource::MaxNameLength, "%s", name);
	TextureSet::iterator found;
	found = Textures.find(Key);
	if (found != Textures.end()) {
		datRef<mcTextureResource> texture = *found;
		if (texture->Loaded) {
			if (Cache)
				Cache->Use(texture->Slot);
			return texture->Texture;
		}
		if (!texture->Requested) {
			int slot = Cache->FindSlot();
			if (Async && Reading)
				return 0;
			if (UseCache) {
				mcUiResourceCache::Slot &entry = Cache->Slots[slot];
				if (Async) {
					if (texture->HasPage && texture->Names) {
						Cache->SetTexture(slot, texture);
						ReadMemory = entry.Memory;
						ReadMemory = GetResourceLoader()->FUN_00615040(&texture->Page, 3, ReadMemory);
						ReadType = READ_TEXTURE;
						Reading = true;
						ReadTexture = texture;
						texture->Requested = true;
					}
				} else {
					Cache->SetTexture(slot, texture);
					texture->Load(entry.Memory, mcUiResourceCache::SlotSize);
				}
			} else {
				texture->Load(0, 0);
				Cache->SetTexture(slot, texture);
			}
			return 0;
		}
	}
	return 0;
}
