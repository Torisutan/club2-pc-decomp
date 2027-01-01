// From src/mchud/hudDamage.c, not exact.
// DrawPiece: retail loads the two integer operands of the vertex sums (X + Height, Y + Width) in the other order; the rest is the same.
// Draw: retail stores damage and rawDamage (the copy before the clamp) in the opposite order; the rest is the same.
#include "mchud/hudDamage.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/cardamage.h"
#include "mcgame/playermgr.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"

// Round 7: 8 variants; 16 lines differ. The order of the operands of the int sums does not follow the source.
// Round 10: int getters for the position, the size and the edges have no effect. Limit reached.
// 0x004A12B0
void hudDamage::DrawPiece(float angle, Vector4 color, bool damaged, const Matrix34 &center, const Matrix34 &position)
{
	const hudDamageShared *shared = Shared.operator->();
	const hudDamageSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	color.w *= damaged ? shared->DamageAlpha : shared->NoDamageAlpha;

	const hudDamageShared::TexData &tex = shared->SinglePlayer;
	float left = (float)tex.X / (float)Texture->Width;
	float right = ((float)tex.Width + (float)tex.X) / (float)Texture->Width;
	float top = (float)tex.Y / (float)Texture->Height;
	float bottom = ((float)tex.Height + (float)tex.Y) / (float)Texture->Height;

	Matrix34 world;
	world.Identity();
	world.MakeRotateZ(angle * (PI / 180.0f));
	Matrix34 rotation = world;
	world.Dot(center, rotation);
	world.Dot(position);
	gfxRenderState::SetWorld(world);
	vglBindTexture(Texture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(color);
	vglTexCoord2f(right, bottom);
	vgl_VERTEX_VCT1((tex.Height + tex.X) * sharedNumViewports->Scaling, tex.Y * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, bottom);
	vgl_VERTEX_VCT1((tex.Height + tex.X) * sharedNumViewports->Scaling, (tex.Width + tex.Y) * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(right, top);
	vgl_VERTEX_VCT1(tex.X * sharedNumViewports->Scaling, tex.Y * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, top);
	vgl_VERTEX_VCT1(tex.X * sharedNumViewports->Scaling, (tex.Width + tex.Y) * sharedNumViewports->Scaling, 0.0f);
	vglEnd();
}

// Two stores differ: of the two copies of damage the exe stores the one that is limited to 1 later (at 14h) first, this stores rawDamage first. With
// rawDamage first in the source the order is right, but both change places on the stack (28 lines). rawDamage right behind damage instead of behind the
// limit put the rest right. About 18 variants.
// 0x004A1840
void hudDamage::Draw()
{
	if (!Visible)
		return;
	float damage = GetPlayer(Player)->GetCar()->GetDamage()->GetDamage() / GetPlayer(Player)->GetCar()->GetDamage()->GetMaxDamage();
	float rawDamage = damage;
	const hudDamageShared *shared = Shared.operator->();
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	const hudDamageSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	if (damage > 1.0f)
		damage = 1.0f;
	float alpha;
	if (damage < shared->BlinkThreshold)
		alpha = 1.0f;
	else
		alpha = Abs(sinf((rawDamage * 10.0f) * datTimeManager::GetElapsedTime()) * 0.8f) + 0.2f;

	const hudDamageShared::TexData &tex = shared->SinglePlayer;
	Matrix34 center;
	center.Identity();
	center.d.Set(tex.CenterX * sharedNumViewports->Scaling * -1.0f, tex.CenterY * sharedNumViewports->Scaling * -1.0f, 0.0f);
	Matrix34 position;
	position.Identity();
	position.d.Set(X, Y, 0.0f);
	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxPipeline::SetViewport(Viewport);
	float angle = shared->FirstPieceStartAngle;
	for (int i = 0; i < hudDamageShared::NumPieces; i++) {
		Vector4 color;
		color = shared->Colors[i];
		DrawPiece(angle, Vector4(color.x, color.y, color.z, alpha), i / (float)hudDamageShared::NumPieces < damage, center, position);
		angle += shared->PieceAngle;
	}
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCamera(camera);
}
