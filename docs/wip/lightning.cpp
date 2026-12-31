// Functions of src/mceffects/lightning.cpp that are not exact yet. The variables are in that file.
#include "../../src/mceffects/lightning.cpp"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"

// 24 instructions differ, 10 variants: the registers of the copy to Points, and the last two instructions before Depth is stored.
// Splits the line at a point near its middle until MaxDepth is reached.
// 0x0050A2F0
void Split(const Vector3 &start, const Vector3 &end)
{
	Spread *= 0.5f;
	Depth++;
	if (Depth > MaxDepth) {
		Points[NumPoints].Set(start);
		NumPoints++;
	} else {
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
	}
	Depth--;
	Spread *= 2.0f;
}

// 20 instructions differ, 10 variants: the exe loads the b axis of the camera before the a axis, which has the higher slot.
// Not tried: declare both, then up.Set(b), right.Set(a).
// Draws two strips that cross each other.
// 0x0050A650
void DrawPoints()
{
	if (NumPoints == 0)
		return;
	float width = LightningWidth;
	Vector3 right = (const Vector3 &)gfxRenderState::GetCamera().a;
	Vector3 up = (const Vector3 &)gfxRenderState::GetCamera().b;
	up.Scale(width);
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

// 16 instructions differ, 12 variants: the order of two products where start is transformed.
// 0x0050A9A0
void DrawLightning(const Vector3 &start, const Vector3 &end, const Matrix34 &matrix, const Vector4 &headColor, const Vector4 &tailColor,
	int depth, int seed, int branches, const Vector3 &bias, float time, bool scatter, float width)
{
	enum { MaxBranches = 5 };

	Bias = bias;
	Time = time;
	float length = start.Dist(end);
	MaxDepth = depth;
	NumPoints = 0;
	LightningWidth = width * 0.2f;
	Depth = 0;
	Spread = length * 0.3f;
	HeadColor = headColor;
	TailColor = tailColor;
	LightningRandom.SetSeed(seed);
	FadeDist2 = start.Dist2(end) * 0.5f;

	Vector3 from = start;
	Vector3 to = end;
	from.Dot(matrix);
	to.Dot(matrix);
	Split(from, to);
	Points[NumPoints] = to;
	NumPoints++;
	UpdateProgress(NumPoints);
	Bias.Set(0.0f, 0.0f, 0.0f);
	DrawPoints();

	Vector4 color;
	Vector3 branchStart, branchEnd;
	int points[MaxBranches];
	Vector3 branchStarts[MaxBranches];
	Vector4 branchColors[MaxBranches];
	int i;
	for (i = 0; i < branches; i++) {
		int point = (int)LightningRandom.frand(0.0f, (float)(NumPoints - 1));
		points[i] = point;
		branchStarts[i] = Points[point];
		GetPointColor(point, NumPoints, branchColors[i]);
	}
	for (i = 0; i < branches; i++) {
		branchStart = branchStarts[i];
		branchEnd = to;
		if (scatter) {
			float range = Spread * 2.0f;
			float randomX = (LightningRandom.frand() - 0.5f) * 2.0f;
			branchEnd.x += randomX * range;
			float randomY = (LightningRandom.frand() - 0.5f) * 2.0f;
			branchEnd.y += randomY * range;
			float randomZ = (LightningRandom.frand() - 0.5f) * 2.0f;
			branchEnd.z += randomZ * range;
		}
		color = branchColors[i];
		DrawLightning(branchStart, branchEnd, M34_IDENTITY, color, tailColor, depth - 1, (int)LightningRandom.frand(0.0f, 65535.0f), branches - 1,
			Vector3(0.0f, 0.0f, 0.0f), 0.0f, scatter, 1.0f);
	}
}
