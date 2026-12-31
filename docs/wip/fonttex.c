// Not exact yet, from src/age/text/fonttex.c.
#include "text/fonttex.h"
#include "data/resource.h"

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
