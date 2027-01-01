// Functions of src/mceffects/sparks.cpp that are not exact yet.
#include "mceffects/mceffects.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "fx/billboard.h"
#include "gfx/color.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "mcgame/mcdata.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vector/matrix44.h"
#include "vector/vector2.h"

// 16 lines, all operands of the same sums; the rest is right since fabs() stands for fabsf(). The exe adds the squares of ownVelocity as
// x, z, y (ours z, x, y; with Vector3(x, y + 3.0f, z) for sparkVelocity x, y, z) and has normal first in two products of the dot product.
// About 45 variants: Dot/DotProduct, Mag/Length, operands swapped, order and place of the declarations, Set/Zero/=, InvScale, Add.
// Compiled alone (not at its place in the source file) the first loop differs much more.
// 0x00506DA0
void FUN_00506da0(const phImpact &impact, const phInst *inst, const Vector3 &velocity, const Matrix34 &matrix, float groundY,
	const phCollider *collider)
{
	Vector3 position;
	phCollider *own, *other;
	int ownPart, otherPart;
	if (impact.ColliderA == collider || impact.GetInstA(-1) == inst) {
		position.Set(impact.Contacts[0].PositionA);
		own = impact.ColliderA;
		other = impact.ColliderB;
		ownPart = impact.Contacts[0].PartA;
		otherPart = impact.Contacts[0].PartB;
	} else {
		position.Set(impact.Contacts[0].PositionB);
		own = impact.ColliderB;
		other = impact.ColliderA;
		ownPart = impact.Contacts[0].PartB;
		otherPart = impact.Contacts[0].PartA;
	}
	Vector3 camera(gfxRenderState::GetCamera().d.x, gfxRenderState::GetCamera().d.y, gfxRenderState::GetCamera().d.z);
	if (camera.Dist(position) > 300.0f)
		return;

	Vector3 relative;
	if (other)
		relative = velocity - other->InertialCS->Velocity;
	else
		relative = velocity;
	Vector3 normal = impact.Contacts[0].Normal;
	float speed = relative.Mag();
	int i;
	for (i = 1; i < impact.NumContacts; i++)
		normal += impact.Contacts[i].Normal;
	if (i > 1) {
		float mag = normal.Mag();
		if (mag > 0.001f)
			normal.Scale(1.0f / mag);
		else
			normal = impact.Contacts[0].Normal;
	}

	Vector3 ownVelocity(0.0f, 0.0f, 0.0f);
	Vector3 otherVelocity(0.0f, 0.0f, 0.0f);
	Matrix34 body = matrix;
	if (own && own->InertialCS)
		own->InertialCS->GetLocalVelocity(position, ownVelocity, ownPart);
	if (other && other->InertialCS)
		other->InertialCS->GetLocalVelocity(position, otherVelocity, otherPart);

	if (body.b.y < 0.3f) {
		int count = (int)ownVelocity.Mag();
		if (count > 25)
			count = 25;
		int num = impact.NumContacts;
		for (int i = 0; i < num; i++) {
			position = impact.Contacts[i].PositionA;
			Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
			Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
			Vector3 velocityVar(2.0f, 2.0f, 2.0f);
			Vector3 sparkVelocity = ownVelocity + Vector3(0.0f, 3.0f, 0.0f);
			FUN_005052b0(count / num, position, sparkVelocity, velocityVar, colorBirth, colorDeath, 1.0f,
				position.y - ownVelocity.y * datTimeManager::GetSeconds() * 2.0f, 0.2f);
		}
	}
	if (speed > 5.0f) {
		float dot = relative.Dot(normal) / speed;
		float limit = normal.y > 0.5f ? 0.7f : 0.6f;
		if (dot < limit && dot > -limit) {
			float energy = (float)fabs(ownVelocity.Mag2() - otherVelocity.Mag2()) * 6.0f;
			ownVelocity.Scale(0.8f);
			int count = (int)(energy * 0.01f);
			if (count > 50)
				count = 50;
			Vector3 velocityVar(1.0f, 6.0f, 1.0f);
			if (LocalRandom.irand(10) == 0)
				velocityVar.Set(2.0f, 12.0f, 2.0f);
			int num = impact.NumContacts;
			for (int i = 0; i < num; i++) {
				position = impact.Contacts[i].PositionA;
				Vector4 colorDeath(0.8f, 0.7f, 0.5f, 0.0f);
				Vector4 colorBirth(0.8f, 0.7f, 0.5f, 1.0f);
				FUN_005052b0(count / num, position - ownVelocity * datTimeManager::GetSeconds() * 2.0f, ownVelocity, velocityVar, colorBirth,
					colorDeath, 1.0f, groundY, 0.2f);
			}
		}
	}
}

struct mcSpark {
	enum { FLAG_NEW = 1, FLAG_VISIBLE = 2 };	// new: it was not seen in the last frame

	int Flags;                           // +0x00
	float Time;                          // +0x04
	float Life;                          // +0x08
	float GroundY;                       // +0x0C, where it bounces
	Vector3 Position;                    // +0x10
	Vector3 Velocity;                    // +0x1C
	Vector3 Screen;                      // +0x28, the position in the last frame, z is 0
	float Size;                          // +0x34
	unsigned int ColorBirth;             // +0x38, packed with red as the lowest byte
	unsigned int ColorDeath;             // +0x3C
};

enum { MaxSparks = 1024, MaxBatch = 32 };

static mcSpark *VisibleSparks[MaxSparks];                // 0x0069E4B0
static mcSpark *ActiveSparks[MaxSparks];                 // 0x0069F4B0
static gfxTexture *SparkTexture;                         // 0x006A04B0
static bool AreSparksUpdated;                            // 0x006A04B4
static int NumSparkUpdates;                              // 0x006A04B8
static int NumActiveSparks;                              // 0x006A04BC
static int NextSpark;                                    // 0x006A04C0
static mcSpark Sparks[MaxSparks];                        // 0x006A04C8

// The three static functions are exact here. They are in this file because only DrawSparks uses them: without it the compiler leaves
// them out.
static inline int ToByte(float value)
{
	return value >= 255.0f ? 255 : value <= 0.0f ? 0 : (int)value;
}

// The color between two that are packed with red as the lowest byte.
// 0x00504E60
static unsigned int LerpColor(unsigned int from, unsigned int to, float t, float alpha)
{
	float fromW = (float)(from >> 24);
	float fromZ = (float)((from >> 16) & 0xff);
	float fromY = (float)((from >> 8) & 0xff);
	float fromX = (float)(from & 0xff);
	float toW = (float)(to >> 24);
	float toZ = (float)((to >> 16) & 0xff);
	float toY = (float)((to >> 8) & 0xff);
	float toX = (float)(to & 0xff);
	float x = (toX - fromX) * t + fromX;
	float y = (toY - fromY) * t + fromY;
	float z = (toZ - fromZ) * t + fromZ;
	float w = ((toW - fromW) * t + fromW) * alpha;
	int red = ToByte(x);
	int green = ToByte(y);
	int blue = ToByte(z);
	int a = ToByte(w);
	return PackColor(red, green, blue, a);
}

// 0x00505070
static unsigned int LerpColor(unsigned int from, unsigned int to, float t)
{
	float fromW = (float)(from >> 24);
	float fromZ = (float)((from >> 16) & 0xff);
	float fromY = (float)((from >> 8) & 0xff);
	float fromX = (float)(from & 0xff);
	float toW = (float)(to >> 24);
	float toZ = (float)((to >> 16) & 0xff);
	float toY = (float)((to >> 8) & 0xff);
	float toX = (float)(to & 0xff);
	float x = (toX - fromX) * t + fromX;
	float y = (toY - fromY) * t + fromY;
	float z = (toZ - fromZ) * t + fromZ;
	float w = (toW - fromW) * t + fromW;
	int red = ToByte(x);
	int green = ToByte(y);
	int blue = ToByte(z);
	int a = ToByte(w);
	return PackColor(red, green, blue, a);
}

// The angle of the direction (x, y), with a continued fraction.
// 0x00506BE0
static float GetAngle(float y, float x)
{
	if (x == 0.0f && y == 0.0f)
		return 0.0f;
	if (x == 0.0f) {
		if (y > 0.0f)
			return PI / 2.0f;
		else
			return -PI / 2.0f;
	}
	float ratio = y / x;
	float t = fabsf(ratio) <= 1.0f ? ratio : 1.0f / ratio;
	float sum = 0.0f;
	int i = 5;
	for (int n = 11; n >= 3; n -= 2, i--)
		sum = i * i * t * t / (n + sum);
	float angle = t / (sum + 1.0f);
	if (ratio > 1.0f)
		angle = PI / 2.0f - angle;
	if (ratio < -1.0f)
		angle = -PI / 2.0f - angle;
	if (x > 0.0f)
		return angle;
	if (y > 0.0f)
		return angle + PI;
	return angle - PI;
}

// 10 variants: the y of move stays on the x87 stack in the exe, where ours goes through memory.
// Round 9 (9 more, 40 lines): x and y as floats, Vector2, Zero(), Vector3 set after the if: no change, or another frame (0x88).
// Now 32 lines: length *= Size before the last call is right. Left: y of move. In the exe both branches leave it on the x87 stack and the
// common code after them stores it. About 30 variants in all: length in both branches, y as a local, ?:, chained assignments.
// Round 10: the inline Mag(x, y) of mathutil.h changes nothing, x and y as floats with it: 128 lines.
// 0x00508250
void DrawSparks()
{
	gfxRenderState::SetWorld(M34_IDENTITY);
	Matrix44 composite = gfxRenderState::GetComposite();
	int numDrawn = 0;
	bool isMultiplayer = CurrentRace.NumViews > 1;
	AreSparksUpdated = false;
	if (!NumActiveSparks)
		return;

	gfxRenderState::SetFog(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetTexture(SparkTexture);
	gfxRenderState::SetWorld(M34_IDENTITY);

	int numVisible = 0;
	int i;
	for (i = 0; i < NumActiveSparks; i++) {
		mcSpark *spark = ActiveSparks[i];
		Vector4 position(spark->Position.x, spark->Position.y, spark->Position.z, 1.0f);
		Vector4 screen;
		composite.Transform(position, screen);
		if (screen.w <= 0.5f) {
			spark->Flags = mcSpark::FLAG_NEW;
		} else {
			spark->Flags |= mcSpark::FLAG_VISIBLE;
			VisibleSparks[numVisible++] = ActiveSparks[i];
		}
	}
	if (!numVisible)
		return;

	int batch = numVisible;
	if (batch > MaxBatch)
		batch = MaxBatch;
	FUN_0057c200(1);
	fxBeginBillboards(batch);
	for (i = 0; i < numVisible; i++) {
		if (numDrawn >= batch) {
			batch = numVisible - i;
			if (batch > MaxBatch)
				batch = MaxBatch;
			fxEndBillboards();
			fxBeginBillboards(batch);
			numDrawn = 0;
		}
		mcSpark *spark = VisibleSparks[i];
		float t = spark->Time / spark->Life;
		if (!isMultiplayer) {
			Vector4 position, screen;
			position.Set(spark->Position, 1.0f);
			composite.Transform(position, screen);
			float invW = 1.0f / screen.w;
			screen.x *= invW;
			screen.y *= invW;
			Vector3 move;
			if (spark->Flags & mcSpark::FLAG_NEW) {
				spark->Screen.x = screen.x;
				spark->Screen.y = screen.y;
				spark->Flags &= ~mcSpark::FLAG_NEW;
				move.Set(0.0f, 0.0f, 0.0f);
			} else {
				move.Set(screen.x - spark->Screen.x, screen.y - spark->Screen.y, 0.0f);
			}
			float length = sqrtf(move.x * move.x + move.y * move.y) * screen.w * 10.0f;
			if (length < -200.0f)
				length = -200.0f;
			else if (length > 200.0f)
				length = 200.0f;
			spark->Screen.Set(screen.x, screen.y, 0.0f);
			float angle = GetAngle(move.y, move.x);
			if (angle < 0.0f)
				angle += PI;
			float alpha = 1.0f - length * 0.1f;
			if (alpha < 0.0f)
				alpha = 0.0f;
			alpha = (alpha + 0.15f) * 0.85f;
			if (screen.w <= 1.0f)
				alpha = (screen.w - 0.5f) * alpha * 2.0f;
			float size = spark->Size * 0.5f;
			unsigned int color = LerpColor(spark->ColorBirth, spark->ColorDeath, t, alpha);
			length *= spark->Size;
			FUN_0057bf60(0, angle, spark->Position.x, spark->Position.y, spark->Position.z, length + size, size, color);
		} else {
			unsigned int color = LerpColor(spark->ColorBirth, spark->ColorDeath, t);
			FUN_0057bf60(0, 0.0f, spark->Position.x, spark->Position.y, spark->Position.z, spark->Size, spark->Size, color);
		}
		numDrawn++;
	}
	fxEndBillboards();
}
