// The rest of src/mcai/ambienttype.cpp.
#include "mcai/ambientvehicle.h"
#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/qsort.h"
#include "gfx/cubemap.h"
#include "gfx/material.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mceffects/carreflection.h"
#include "mcaudio/impactsound.h"
#include "mclevel/envmap.h"
#include "mclevel/level.h"
#include "model/getpivot.h"
#include "ph/archmgr.h"
#include "ph/bound.h"
#include "ph/boundbox.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

extern Vector2 SteerDirections[512];

// Not exact: 10 versions. Only the place of mov ecx, eax before the call of AddType.
// Another 4: no change.
// 0x004F4F90
aiAmbientVehicleType::aiAmbientVehicleType()
{
	Loaded = false;
	Manager = aiAmbientVehicleManager::GetInstance();
	Manager->AddType(this);
	memset(Name, 0, sizeof(Name));
	CenterOfGravity = 0.5f;
	TireGrip = 0.5f;
	SuspensionTension = 1.0f;
	SuspensionDamping = 0.05f;
	SuspensionTravel = 0.15f;
	TireTension = 1.0f;
	TireDamping = 0.1f;
	TireStretch = 0.075f;
	SpeedCoeff = 1.0f;
	ImpulseLimit = 2000.0f;
	CollideFriction = 0.25f;
	CollideElasticity = 0.4f;
	SoundDrive[0] = 0;
	SoundDriveVolume = 0.8f;
	SoundDriveInnerRadius = 5.0f;
	SoundDriveOuterRadius = 50.0f;
	SoundDriveDriveIdle = 0.75f;
	SoundDriveDriveFast = 1.5f;
	SoundHorn[0] = 0;
	SoundHornLoop[0] = 0;
	SoundHornVolume = 0.5f;
	SoundHornInnerRadius = 10.0f;
	SoundHornOuterRadius = 50.0f;
	SoundSpecial1[0] = 0;
	SoundSpecial2[0] = 0;
	SoundSpecialVolume = 1.0f;
	HornTune1[0] = -1.0f;
	SoundSkidPitchScale = 0.1f;
	SoundSkidPitchMin = 1.2f;
	SoundSkidPitchMax = 0.9f;
	SoundSkidVolumeScale = 0.07f;
	SoundSkidVolumeMin = 0.1f;
	SoundSkidVolumeMax = 0.45f;
	ImpactSound = 0;
	const float halfWidth = 0.85f;
	const float halfLength = 2.2f;
	HalfSize.x = halfWidth;
	HalfSize.y = halfLength;
	Height = 2.0f;
	Unknown1C0 = halfLength;
	FrontLength = halfLength;
	Unknown1D8 = halfWidth * halfWidth + halfLength * halfLength;
	Radius = sqrtf(halfWidth * halfWidth + halfLength * halfLength);
	Weight = 9800.0f;
	SuspensionSpring = 1000.0f;
	SuspensionDamper = 50.0f;
	TireSpring = 1000.0f;
	TireDamper = 100.0f;
	BreakImpulse2 = 4000000.0f;
	Kind = KIND_CAR;

	for (int i = 0; i < NumLods; i++) {
		Models[i] = 0;
		TrailerModels[i] = 0;
		for (int j = 0; j < MaxWheels; j++) {
			WheelModels[i][j] = 0;
			WheelPositions[j].Set(0.0f, 0.0f, 0.0f);
		}
	}
	for (int i = 0; i < 4; i++)
		Unknown5E4[i] = 0;
	Textures = 0;
	NumTextures = 0;
	TextureIndex = 0;
	FirstTexture = 0;
	CurrentTexture = 0;
	NumWheels = 0;

	for (int i = 0; i < 2; i++) {
		LightMatrices[0][i] = M34_IDENTITY;
		LightMatrices[1][i] = M34_IDENTITY;
		LightMatrices[1][i].Scale(1.0f, 1.0f, -1.0f);
		LightMatrices[2][i] = M34_IDENTITY;
		LightMatrices[3][i] = M34_IDENTITY;
	}
	LightMatrices[2][1].Scale(1.0f, 1.0f, -1.0f);
	LightMatrices[3][1].Scale(1.0f, 1.0f, -1.0f);
	HasLights = 0;
	Unknown4A8[0] = 0;
	Unknown4A8[1] = 0;
	Unknown4A8[2] = 0;
	Unknown4A8[3] = 0;

	for (int i = 0; i < 4; i++) {
		SirenColors[i].Set(1.0f);
		Unknown5C0[i] = 0;
		SirenMatrices[i].Identity();
	}
	for (int i = 0; i < 2; i++)
		Unknown5D0[i] = 0;
	CenterHeight = 1.0f;
	WheelSpin = 0.0f;
	AxleOffset = 0.0f;
	for (int i = 0; i < 512; i++) {
		float angle = i * (2 * PI / 512);
		SteerDirections[i].Set(sinf(angle), cosf(angle));
	}
	NumArchetypes = 0;
	Archetypes = 0;
	NumInstances = 0;
}
