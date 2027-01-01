// The file name and all names are ours.
#include "mceffects/mceffects.h"

#include "data/random.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector4.h"

// Not static: the compiler keeps the order of stores to them, as it does where others can change them.
float LightningWidth = 0.1f;                             // 0x00662DEC
datRandom LightningRandom;                               // 0x00662DF0
int MaxDepth;                                            // 0x006B0998
int Depth;                                               // 0x006B099C
int NumPoints;                                           // 0x006B09A0
float Spread;                                            // 0x006B09A4
float Progress;                                          // 0x006B09A8
float FadeDist2;                                         // 0x006B09AC
float Time;                                              // 0x006B09B0
gfxTexture *LightningTexture;                            // 0x006B09B4
Vector4 TailColor;                                       // 0x006B09B8
Vector3 Points[64];                                      // 0x006B09C8
Vector4 HeadColor;                                       // 0x006B0CC8
Vector3 Bias;                                            // 0x006B0CD8

// Splits the line at a point near its middle until MaxDepth is reached.
// 0x0050A2F0
void Split(const Vector3 &start, const Vector3 &end)
{
	Spread *= 0.5f;
	Depth++;
	if (Depth > MaxDepth) {
		Points[NumPoints] = start;
		NumPoints++;
		Depth--;
		Spread *= 2.0f;
		return;
	}

	Vector3 middle, half;
	middle.Subtract(end, start);
	half.Scale(middle, 0.5f);
	middle.Add(half, start);
	float range = Spread;
	if (Depth == 1) {
		middle.Add(Bias);
	} else {
		float randomX = (LightningRandom.frand() - 0.5f) * 2.0f;
		middle.x += randomX * range;
		float randomY = (LightningRandom.frand() - 0.5f) * 2.0f;
		middle.y += randomY * range;
		float randomZ = (LightningRandom.frand() - 0.5f) * 2.0f;
		middle.z += randomZ * range;
	}
	Split(start, middle);
	Split(middle, end);
	Depth--;
	Spread *= 2.0f;
}

// 0x0050A4D0
void LoadLightning()
{
	LightningTexture = gfxGetTexture("fx_lightning", 1, 0);
}

// 0x0050A4F0
void FreeLightning()
{
	gfxReleaseTexture(LightningTexture);
}

// 0x0050A500
void UpdateProgress(int)
{
	Progress = Time * 10.0f;
}

// 0x0050A520
void GetPointColor(int point, int count, Vector4 &color)
{
	Vector3 head;
	head.Lerp(Progress, Points[0], Points[count - 1]);
	const Vector3 &position = Points[point];
	float x = position.x - head.x;
	float y = position.y - head.y;
	float z = position.z - head.z;
	float t = Mag2(x, y, z) / FadeDist2;
	t = t > 1.0f ? 1.0f : t < 0.0f ? 0.0f : t;
	color.Lerp(t, HeadColor, TailColor);
}

// Draws two strips that cross each other.
// 0x0050A650
void DrawPoints()
{
	if (NumPoints == 0)
		return;
	float width = LightningWidth;
	Vector3 up = (const Vector3 &)gfxRenderState::GetCamera().b;
	up.Scale(width);
	Vector3 right = (const Vector3 &)gfxRenderState::GetCamera().a;
	right.Scale(width);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetTexture(LightningTexture);

	vglBegin(gfxTriangleStrip, NumPoints * 2);
	int i;
	for (i = 0; i < NumPoints; i++) {
		Vector4 color;
		GetPointColor(i, NumPoints, color);
		vglColor(color);
		vglTexCoord2f(0.0f, 0.0f);
		vgl_VERTEX_VCT1(Points[i].x + up.x, Points[i].y + up.y, Points[i].z + up.z);
		vglTexCoord2f(1.0f, 1.0f);
		vgl_VERTEX_VCT1(Points[i].x - up.x, Points[i].y - up.y, Points[i].z - up.z);
	}
	vglEnd();

	vglBegin(gfxTriangleStrip, NumPoints * 2);
	for (i = 0; i < NumPoints; i++) {
		Vector4 color;
		GetPointColor(i, NumPoints, color);
		vglColor(color);
		vglTexCoord2f(0.0f, 0.0f);
		vgl_VERTEX_VCT1(Points[i].x + right.x, Points[i].y + right.y, Points[i].z + right.z);
		vglTexCoord2f(1.0f, 1.0f);
		vgl_VERTEX_VCT1(Points[i].x - right.x, Points[i].y - right.y, Points[i].z - right.z);
	}
	vglEnd();
}
