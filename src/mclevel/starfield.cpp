#include "mclevel/starfield.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/texture.h"
#include "mceffects/halton.h"
#include "mcgame/mcdata.h"

// 0x00525230
mcStarfield::~mcStarfield()
{
	gfxReleaseTexture(Texture);
}

// 0x00525250
void mcStarfield::FileIO(datParser &parser)
{
	parser.AddValue("m_sizeMod", &SizeMod);
	parser.AddValue("m_colorMod", &ColorMod);
}
