// The functions of src/mceffects/mcSwPtx.cpp that do not match yet.
#include "mceffects/swptx.h"

#include "data/timemgr.h"
#include "swptx/birth.h"

// All instructions are right, only the stack frame is 12 bytes too small: the two results of operator * share a place here (that of the
// parameter, which is no longer needed), in the exe the second one has its own. 10 variants.
// 0x005033C0
void mcWaterTrail::Update(Matrix34 matrix, bool active, float amount)
{
	Positions[Next] = matrix.d;
	Positions[Next].y += 0.4f;
	Matrices[Next] = matrix;
	if (active)
		Colors[Next] = Tune.Color;
	else
		Colors[Next].Set(Tune.Color.x, Tune.Color.y, Tune.Color.z, 0.0f);
	Sizes[Next].x = 0.0f;
	Sizes[Next].y = 0.0f;
	Next++;
	if (Next >= Num)
		Next = 0;

	for (int i = 0; i < Num; i++) {
		Sizes[i].x += datTimeManager::GetSeconds() * Tune.SizeRate.x;
		Sizes[i].y += datTimeManager::GetSeconds() * Tune.SizeRate.y;
		Colors[i].x += datTimeManager::GetSeconds() * Tune.ColorRate.x;
		Colors[i].y += datTimeManager::GetSeconds() * Tune.ColorRate.y;
		Colors[i].z += datTimeManager::GetSeconds() * Tune.ColorRate.z;
		Colors[i].w += datTimeManager::GetSeconds() * Tune.ColorRate.w;
		if (Colors[i].x < 0.0f)
			Colors[i].x = 0.0f;
		if (Colors[i].y < 0.0f)
			Colors[i].y = 0.0f;
		if (Colors[i].z < 0.0f)
			Colors[i].z = 0.0f;
		if (Colors[i].w < 0.0f)
			Colors[i].w = 0.0f;
	}

	Vector3 velocity = System->Rule->Velocity;
	Vector3 velocityVar = System->Rule->VelocityVar;
	System->Rule->Velocity = velocity * amount;
	System->Rule->VelocityVar = velocityVar * amount;
	if (active) {
		float births = amount * 2.0f;
		int count = (int)births;
		BirthCount += births - count;
		if (BirthCount > 1.0f) {
			count += (int)BirthCount;
			BirthCount -= (int)BirthCount;
		}
		int index = Next - 1;
		for (int i = 0; i < Num; i++) {
			if (index < 0)
				index = Num - 1;
			for (int j = 0; j < count; j++) {
				System->Position = Positions[index];
				System->BirthRotated(1, Matrices[index]);
			}
			index--;
		}
	}
	System->Rule->Velocity = velocity;
	System->Rule->VelocityVar = velocityVar;
}
