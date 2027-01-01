#include "mclevel/starfield.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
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

// 0x00525290
void mcStarfield::Draw(const Matrix34 &)
{
	for (int i = 0; i < NUM_STARS; i++) {
		float flicker = LocalRandom.frand() * 0.2f + 0.8f;
		Vector4 color(Stars[i].Color);
		color.Multiply(ColorMod);
		Sprites[i].Color = PackColor(color.x, color.y, color.z, flicker * color.w);
	}
	gfxBeginSprites();
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	gfxDrawSprites(1, Sprites, Frames, NUM_STARS);
	gfxEndSprites();
}
