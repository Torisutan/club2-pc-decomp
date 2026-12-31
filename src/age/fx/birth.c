#include "fx/birth.h"
#include "fx/ptx.h"
#include "data/parser.h"
#include "data/random.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"

// The names of these two are ours.
inline float RandomSpread(float range)
{
	return (LocalRandom.frand() - 0.5f) * range;
}

inline int RandomBetween(int first, int last)
{
	return LocalRandom.irand() % (last - first + 1) + first;
}

// 0x00579370
void RandomVector(Vector3 &out, const Vector3 &middle, const Vector3 &range)
{
	out.x = middle.x + RandomSpread(range.x);
	out.y = middle.y + RandomSpread(range.y);
	out.z = middle.z + RandomSpread(range.z);
}

// 0x00579440
asBirthRule::asBirthRule()
{
	Position.Zero();
	PositionVar.Zero();
	Velocity.Zero();
	VelocityVar.Zero();
	Life = 1.0f;
	LifeVar = 0.0f;
	Mass = 1.0f;
	MassVar = 0.0f;
	Radius = 1.0f;
	RadiusVar = 0.0f;
	Drag = 0.0f;
	DragVar = 0.0f;
	Damp = 1.0f;
	DampVar = 0.0f;
	TexFrameStart = TexFrameEnd = 0;
	InitialBlast = 0;
	SpewRate = 0.0f;
	SpewTimeLimit = 0.0f;
	Gravity = -9.8f;
	Height = 0.0f;
	Intensity = 1.0f;
	OnSparkAdded = 0;
	DRadius = 0.0f;
	Color[0] = Color[1] = Color[2] = Color[3] = 255;
	DRadiusVar = 0.0f;
	DAlpha = 0;
	DAlphaVar = 0;
	DRotation = 0;
	DRotationVar = 0;
	BirthFlags = 0;
}

// 0x00579510
const char *asBirthRule::GetClassName()
{
	return "asBirthRule";
}

// 0x00579520
const char *asBirthRule::GetDirName()
{
	return "tune/effects";
}

// 0x005798B0
void asBirthRule::FileIO(datParser &parser)
{
	parser.AddValue("Position", &Position);
	parser.AddValue("PositionVar", &PositionVar);
	parser.AddValue("Velocity", &Velocity);
	parser.AddValue("VelocityVar", &VelocityVar);
	parser.AddValue("Life", &Life);
	parser.AddValue("LifeVar", &LifeVar);
	parser.AddValue("Mass", &Mass);
	parser.AddValue("MassVar", &MassVar);
	parser.AddValue("Radius", &Radius);
	parser.AddValue("RadiusVar", &RadiusVar);
	parser.AddValue("Drag", &Drag);
	parser.AddValue("DragVar", &DragVar);
	parser.AddValue("Damp", &Damp);
	parser.AddValue("DampVar", &DampVar);
	parser.AddValue("DRadius", &DRadius);
	parser.AddValue("DRadiusVar", &DRadiusVar);
	parser.AddValue("DAlpha", &DAlpha);
	parser.AddValue("DAlphaVar", &DAlphaVar);
	parser.AddValue("DRotation", &DRotation);
	parser.AddValue("DRotationVar", &DRotationVar);
	parser.AddValue("InitialBlast", &InitialBlast);
	parser.AddValue("SpewRate", &SpewRate);
	parser.AddValue("SpewTimeLimit", &SpewTimeLimit);
	parser.AddValue("Gravity", &Gravity);
	parser.AddValue("TexFrameStart", &TexFrameStart);
	parser.AddValue("TexFrameEnd", &TexFrameEnd);
	parser.AddValue("BirthFlags", &BirthFlags);
	parser.AddValue("Height", &Height);
	parser.AddValue("Intensity", &Intensity);
	parser.AddValue("Color", (int *)Color);
}
