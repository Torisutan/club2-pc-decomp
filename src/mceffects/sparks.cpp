// The file name is ours, and so are the names. The code is between chunks.cpp and explosion.cpp in the exe.
#include "mceffects/mceffects.h"

#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "vector/mathutil.h"
#include "vector/matrix44.h"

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

static float SparkSpeed = 1.0f;                          // 0x00662DBC
static Vector3 SparkGravity(0.0f, -9.8f, 0.0f);          // 0x00662DC0

// 0x00505280
void ResetSparks()
{
	NumActiveSparks = 0;
	for (int i = 0; i < MaxSparks; i++) {
		Sparks[i].Life = 1.0f;
		Sparks[i].Time = 1.0f;
	}
}

static inline unsigned int PackColorReverse(const Vector4 &color)
{
	return (((unsigned char)(color.w * 255.0f) << 8 | (unsigned char)(color.z * 255.0f)) << 8 | (unsigned char)(color.y * 255.0f)) << 8 |
		(unsigned char)(color.x * 255.0f);
}

// 0x005052B0
void FUN_005052b0(int count, const Vector3 &position, const Vector3 &velocity, const Vector3 &velocityVar, const Vector4 &colorBirth,
	const Vector4 &colorDeath, float life, float groundY, float size)
{
	float seconds = datTimeManager::GetSeconds() * SparkSpeed;
	for (int i = 0; i < count; i++) {
		float t = (float)i / count;
		Vector3 v;
		v = velocity;
		float randomX = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.x += randomX * velocityVar.x;
		float randomY = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.y += randomY * velocityVar.y;
		float randomZ = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.z += randomZ * velocityVar.z;
		Sparks[NextSpark].Position = position + velocity * t * seconds;
		Sparks[NextSpark].Velocity = v;
		Sparks[NextSpark].ColorBirth = PackColorReverse(colorBirth);
		Sparks[NextSpark].ColorDeath = PackColorReverse(colorDeath);
		Sparks[NextSpark].Life = life;
		Sparks[NextSpark].Time = 0.0f;
		Sparks[NextSpark].Size = size * 0.2f;
		Sparks[NextSpark].GroundY = groundY;
		Sparks[NextSpark].Flags = mcSpark::FLAG_NEW;
		NextSpark++;
		if (NextSpark >= MaxSparks)
			NextSpark = 0;
	}
}

// 0x00505F20
void UpdateSparks()
{
	float scale = datTimeManager::GetSeconds() * 30.0f;
	float invTimeWarp = 1.0f / datTimeManager::GetTimeWarp();
	float seconds = invTimeWarp * datTimeManager::GetSeconds() * SparkSpeed;
	Vector3 gravity = SparkGravity * seconds;
	NumActiveSparks = 0;
	for (int i = 0; i < MaxSparks; i++) {
		Sparks[i].Time += seconds;
		if (Sparks[i].Time >= Sparks[i].Life)
			continue;
		ActiveSparks[NumActiveSparks++] = &Sparks[i];
		Sparks[i].Velocity += gravity;
		Sparks[i].Velocity.Subtract(Sparks[i].Velocity * 0.03f);
		Vector3 step;
		step = Sparks[i].Velocity;
		step.Scale(seconds);
		Sparks[i].Position += step;
		if (Sparks[i].Position.y < Sparks[i].GroundY) {
			Sparks[i].Position.y = Sparks[i].GroundY + 0.001f;
			if (Sparks[i].Velocity.y < 0.0f) {
				float bounce = LocalRandom.frand() * 0.4f + 0.4f;
				Vector3 factor(bounce, -bounce, bounce);
				factor.Scale(scale);
				Sparks[i].Velocity.Multiply(factor);
			}
		}
	}
	NumSparkUpdates++;
	AreSparksUpdated = true;
}

// 0x00506D20
void StopSparks()
{
	NumActiveSparks = 0;
	AreSparksUpdated = false;
}

// 0x00506D30
void LoadSparks()
{
	SparkTexture = gfxGetTexture("fx_spark_x", true, false);
	NextSpark = 0;
	SparkGravity.Set(0.0f, -9.8f, 0.0f);
	NumActiveSparks = 0;
}

// 0x00506D80
void FreeSparks()
{
	NumActiveSparks = 0;
	gfxReleaseTexture(SparkTexture);
}

// 0x005073F0
void FUN_005073f0(int count, const Vector3 &start, const Vector3 &end, const Vector3 &velocity, const Vector3 &velocityVar,
	const Vector4 &colorBirth, const Vector4 &colorDeath, float life, float groundY, float size)
{
	float seconds = datTimeManager::GetSeconds() * SparkSpeed;
	Vector3 way = end - start;
	for (int i = 0; i < count; i++) {
		float t = (float)i / count;
		Vector3 position = start + way * t;
		Vector3 v;
		v = velocity;
		float randomX = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.x += randomX * velocityVar.x;
		float randomY = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.y += randomY * velocityVar.y;
		float randomZ = (LocalRandom.frand() - 0.5f) * 2.0f;
		v.z += randomZ * velocityVar.z;
		Sparks[NextSpark].Position = position + velocity * t * seconds;
		Sparks[NextSpark].Velocity = v;
		Sparks[NextSpark].ColorBirth = PackColorReverse(colorBirth);
		Sparks[NextSpark].ColorDeath = PackColorReverse(colorDeath);
		Sparks[NextSpark].Life = life;
		Sparks[NextSpark].Time = 0.0f;
		Sparks[NextSpark].Size = size * 0.2f;
		Sparks[NextSpark].GroundY = groundY;
		Sparks[NextSpark].Flags = mcSpark::FLAG_NEW;
		NextSpark++;
		if (NextSpark >= MaxSparks)
			NextSpark = 0;
	}
}
