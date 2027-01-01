// Functions of src/mceffects/lightning.cpp that are not exact yet. The variables are in that file.
#include "../../src/mceffects/lightning.cpp"

// 16 instructions differ, 12 variants: the order of two products where start is transformed.
// Round 9 (17 more, 24 lines by the count now used): Transform, Set, one vector after the other, products through DotProduct: not better.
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
