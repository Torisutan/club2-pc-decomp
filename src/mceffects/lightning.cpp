// The file name and all names are ours.
#include "mceffects/mceffects.h"

#include "data/random.h"
#include "gfx/texture.h"
#include "vector/mathutil.h"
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
