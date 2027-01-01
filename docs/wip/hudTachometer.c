// From src/mchud/hudTachometer.c, not exact.
// Differs only around the gfxDrawRect call: retail pushes the 0 before the color earlier (order of two pushes); stack offsets shift with it.
#include "mchud/hudTachometer.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "mcgame/playermgr.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vehicle/engine.h"
#include "vehicle/sim.h"

// Round 7: 5 variants; 14 lines differ.
// Round 9: 4 more without effect: the right and bottom edge or the size in locals, no (int), PackColor. Only the stores before fild move.
// Round 10: int getters for the size of the texture have no effect. Limit reached.
// 0x0049F920
void hudTachometer::Draw()
{
	if (!Visible)
		return;
	const hudTachometerShared *shared = Shared.operator->();
	const hudTachometerSharedNumViewports *sharedNumViewports = SharedNumViewports.operator->();
	float rpm = Engine->CurrentRPM / Engine->MaxRPM;
	float left = (float)shared->Tex.NeedleX / (float)Texture->Width;
	float right = ((float)shared->Tex.NeedleWidth + (float)shared->Tex.NeedleX) / (float)Texture->Width;
	float top = (float)shared->Tex.NeedleY / (float)Texture->Height;
	float bottom = ((float)shared->Tex.NeedleHeight + (float)shared->Tex.NeedleY) / (float)Texture->Height;
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();

	// The needle turns around its center, then it goes to the center of the dial.
	Matrix34 center;
	center.Identity();
	center.d.Set(shared->Tex.NeedleCenterX * sharedNumViewports->Scaling * -1.0f, shared->Tex.NeedleCenterY * sharedNumViewports->Scaling * -1.0f, 0.0f);
	Matrix34 needle;
	needle.Identity();
	needle.MakeRotateZ((Abs(shared->MaxRpmAngle - shared->ZeroRpmAngle) * rpm + shared->ZeroRpmAngle) * (PI / 180.0f));
	Matrix34 position;
	position.Identity();
	position.d.Set(Shared->CenterX * sharedNumViewports->Scaling + X, Shared->CenterY * sharedNumViewports->Scaling + Y, 0.0f);
	Matrix34 rotation;
	rotation.Dot(center, needle);
	needle.Dot(rotation, position);

	gfxRenderState::SetZTestEnable(false);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetCamera(M34_IDENTITY);
	gfxPipeline::SetViewport(Viewport);
	gfxRenderState::SetTexture(Dial);
	gfxDrawRect(X, Y, (int)(Dial->Width * sharedNumViewports->Scaling + X), (int)(Dial->Height * sharedNumViewports->Scaling + Y),
		0, Dial->Height, Dial->Width, 0, 0xFFFFFFFF, 0, 0, 0.0f);

	gfxRenderState::SetWorld(needle);
	vglBindTexture(Texture);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(0xFFFFFFFF);
	vglTexCoord2f(right, bottom);
	vgl_VERTEX_VCT1((shared->Tex.NeedleX + shared->Tex.NeedleWidth) * sharedNumViewports->Scaling, shared->Tex.NeedleY * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(right, top);
	vgl_VERTEX_VCT1((shared->Tex.NeedleX + shared->Tex.NeedleWidth) * sharedNumViewports->Scaling,
		(shared->Tex.NeedleY + shared->Tex.NeedleHeight) * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, bottom);
	vgl_VERTEX_VCT1(shared->Tex.NeedleX * sharedNumViewports->Scaling, shared->Tex.NeedleY * sharedNumViewports->Scaling, 0.0f);
	vglTexCoord2f(left, top);
	vgl_VERTEX_VCT1(shared->Tex.NeedleX * sharedNumViewports->Scaling, (shared->Tex.NeedleY + shared->Tex.NeedleHeight) * sharedNumViewports->Scaling, 0.0f);
	vglEnd();
	gfxPipeline::SetViewport(viewport);
	gfxRenderState::SetCamera(camera);
}
