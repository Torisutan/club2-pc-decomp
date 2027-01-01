#include "cranimation/frame.h"
#include "gfx/shader.h"
#include "mcgame/mcdata.h"
#include "mclevel/level.h"
#include "vector/matrix34.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Only the index i: retail keeps it in one register and scales it in each address, ours makes a second one that counts bytes.
// 48 lines now with pointers to the angles of the bone. Round 11 (11 variants): with values[i] 64, or 60 when values is declared only inside the last if; a
// reference to the frame, references to the three values, inline functions for them, ?: are worse. Retail stores values[i] before it loads values[i + 1].
// 0x0047A4D0
void mcBangerType::FixAngles(crAnimation *animation)
{
	for (int i = 3; i < animation->ValueCount; i += 3) {
		for (int frame = 1; frame < animation->FrameCount; frame++) {
			short *values = &animation->Frames[frame].Values[i];
			short *previous = &animation->Frames[frame - 1].Values[i];
			int difference = values[0] - previous[0];
			if (difference > 0x7fff)
				difference -= 0x10000;
			else if (difference < -0x8000)
				difference += 0x10000;
			if (abs(difference) > 0x4000) {
				if (values[0] > 0)
					values[0] -= 0x7fff;
				else
					values[0] += 0x7fff;
				if (values[1] > 0)
					values[1] -= 0x7fff;
				else
					values[1] += 0x7fff;
				if (values[2] > 0)
					values[2] = 0x7fff - values[2];
				else
					values[2] = -0x7fff - values[2];
			}
		}
	}
}

// Only the order of the products in two inline functions: Transform on the corner of the glass, and Cross for UnknownAxis114.
// 0x0047AB60
void mcBangerType::Load(datBaseTokenizer &tokenizer)
{
	if (!BANGERPTX) {
#line 259
		BANGERPTX = NEW swPtxPool(1024);
		SWPTX->Add(BANGERPTX);
	}
	tokenizer.MatchToken("prop_template");
	char typeName[256];
	tokenizer.GetToken(typeName, sizeof(typeName));
	SetName(typeName);
#line 280 "bangertype.cpp"
	tokenizer.MatchToken("{");
	tokenizer.MatchToken("animation:");
	Animated = tokenizer.GetInt();
	if (Animated) {
#line 307
		Skeleton = NEW crSkeletonData;
		if (Skeleton->Load(GetName())) {
			Animation = crAnimation::Create(GetName(), true);
			FixAngles(Animation);
		} else {
			delete Skeleton;
			Skeleton = 0;
			Animated = false;
			Warningf("load %s animation failed\n", GetName());
		}
	}
	tokenizer.MatchToken("numparts:");
	NumParts = tokenizer.GetInt();
	int parts = 0;
	int particles = 0;
	if (NumParts) {
#line 335
		Parts = NEW mcBangerPartType *[NumParts];
		for (int i = 0; i < NumParts; i++) {
			tokenizer.MatchToken("part");
			tokenizer.GetInt();
			tokenizer.MatchToken("{");
			tokenizer.MatchToken("name:");
			char name[64];
			tokenizer.GetToken(name, sizeof(name));
			int length = strlen(Name);
			Vector3 offset;
			tokenizer.MatchToken("offset:");
			tokenizer.GetVector(offset);
			tokenizer.MatchToken("}");
			const char *partName = &name[length + 1];
			if (strncmp(partName, "particle", 8)) {
				if (!strncmp(partName, "glass", 5)) {
					char modelName[64];
					formatf(modelName, sizeof(modelName), "%s_0", name);
					gfxModel *model = gfxGetModel(LEVEL->PropFolder, modelName, 0, 0x112);
					if (model) {
						Effects |= 1 << GLASS;
						Vector3 corner;
						Vector3 center(0.0f, 0.0f, 0.0f);
						Vector3 side1, side2, normal, target;
						Matrix34 matrix, inverse;
						int vertex;
						for (vertex = 0; vertex < model->GetVertexCount(); vertex++) {
							model->GetVertex(corner, vertex);
							center.Add(corner);
						}
						center.InvScale((float)vertex);
						model->GetVertex(corner, 0);
						side1.Subtract(center, corner);
						model->GetVertex(corner, 1);
						side2.Subtract(center, corner);
						normal.Cross(side1, side2);
						normal.Normalize();
						if (normal.Dot(Vector3(0.0f, 0.0f, -1.0f)) < 0.0f)
							normal.Scale(-1.0f);
						target.Add(center, normal);
						matrix.LookAt(center, target);
						inverse.Inverse(matrix);
						inverse.Transform(corner);
#line 410
						Glass = NEW mcBangerGlass;
						Glass->Width = fabsf(corner.x * 2.0f);
						Glass->Height = fabsf(corner.y * 2.0f);
						Glass->Columns = 10;
						Glass->Rows = 10;
						Glass->Matrix = matrix;
						Glass->Texture = model->Shaders[0]->Texture0;
						if (Glass->Texture)
							Glass->Texture->AddRef();
						Glass->Unknown44 = 1.0f;
						Glass->Unknown48 = 1.0f;
						gfxReleaseModel(model);
					}
				} else {
#line 453
					Parts[parts] = NEW mcBangerPartType;
					Parts[parts]->SetName(name);
					Parts[parts]->SetOffset(offset);
					parts++;
				}
			} else if (!strncmp(partName, "particle_explosion", 18)) {
				Effects |= 1 << EXPLOSION;
			} else if (!strncmp(partName, "particle_spark", 14)) {
				Effects |= 1 << SPARK;
#line 471
				Spark = NEW mcBangerBirthRule;
				Spark->SetName(Name);
				Spark->parFileIO::Load();
			} else {
				strcat(name, "_0");
				ParticleModels[particles] = gfxGetModel(LEVEL->PropFolder, name, 0, 0x112);
				if (ParticleModels[particles]) {
					ParticleTextures[particles] = ParticleModels[particles]->Shaders[0]->Texture0;
					char ruleName[64];
					formatf(ruleName, sizeof(ruleName), "%s", partName);
					BirthRules[particles] = mcBangerBirthRule::Get(ruleName);
					if (!strncmp(partName, "particle_firehydrant", 20)) {
						BirthRules[particles]->SetTexture(ParticleTextures[particles], 8, 8);
						BANGERPTX->SetTexture(ParticleTextures[particles], 8);
					} else {
						BirthRules[particles]->SetTexture(ParticleTextures[particles], 8, 8);
						BANGERPTX->SetTexture(ParticleTextures[particles], 8);
					}
					ParticleOffsets[particles] = offset;
					char message[64];
					formatf(message, sizeof(message), "too many particle types attached to %s\n", CurrentRace.GetCityName());
					particles++;
				}
			}
		}
		NumParts = parts;
		NumParticles = particles;
	} else {
		Parts = 0;
	}
	if (tokenizer.CheckToken("constraint")) {
		tokenizer.MatchToken("{");
		if (tokenizer.CheckToken("translationDOF:")) {
			TranslationDOF = tokenizer.GetInt();
			tokenizer.MatchToken("translationDir:");
			tokenizer.GetVector(TranslationDir);
			Constrained = true;
		} else {
			TranslationDOF = 3;
			TranslationDir.Set(0.0f, 1.0f, 0.0f);
		}
		if (tokenizer.CheckToken("rotationDOF:")) {
			RotationDOF = tokenizer.GetInt();
			tokenizer.MatchToken("rotationDir:");
			tokenizer.GetVector(RotationDir);
			if (tokenizer.CheckToken("rotationLim:"))
				RotationLim = tokenizer.GetFloat();
			if (tokenizer.CheckToken("rotationRestore:"))
				RotationRestore = tokenizer.GetFloat();
			Constrained = true;
		} else {
			RotationDOF = 3;
			RotationDir.Set(0.0f, 1.0f, 0.0f);
			RotationLim = 0.48f * PI;
			RotationRestore = 4.0f;
		}
		if (fabsf(RotationDir.x) > 0.5f)
			UnknownAxis108.Set(RotationDir.z, 0.0f, -RotationDir.x);
		else if (fabsf(RotationDir.y) > 0.5f)
			UnknownAxis108.Set(-RotationDir.y, RotationDir.x, 0.0f);
		else
			UnknownAxis108.Set(0.0f, -RotationDir.x, RotationDir.y);
		UnknownAxis108.Normalize();
		UnknownAxis114.Cross(RotationDir, UnknownAxis108);
		tokenizer.MatchToken("}");
	} else {
		TranslationDOF = 3;
		TranslationDir.Set(0.0f, 1.0f, 0.0f);
		RotationDOF = 3;
		RotationDir.Set(0.0f, 1.0f, 0.0f);
		UnknownAxis108.Set(-1.0f, 0.0f, 0.0f);
		UnknownAxis114.Set(0.0f, 0.0f, 1.0f);
		RotationLim = 0.48f * PI;
		RotationRestore = 4.0f;
	}
	if (tokenizer.CheckToken("FixedObject:"))
		FixedObject = tokenizer.GetByte();
	if (tokenizer.CheckToken("Obstacle:"))
		Obstacle = tokenizer.GetByte();
	if (tokenizer.CheckToken("GfxOnly:"))
		GfxOnly = tokenizer.GetByte();
	if (tokenizer.CheckToken("Drivable:"))
		Drivable = tokenizer.GetByte();
	if (tokenizer.CheckToken("Far:"))
		Far = tokenizer.GetByte();
	tokenizer.MatchToken("}");
}
