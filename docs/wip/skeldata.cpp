// Not exact yet, from src/age/cranimation/skeldata.cpp.
#include "cranimation/skeldata.h"
#include <string.h>

// The code is the same as retail except for registers: j is in a register here and on the stack there.
// Pairs each bone called ..._l with the one called ..._r.
// 0x005DE9F0
void crSkeletonData::InitMirror()
{
	for (int i = 0; i < BoneCount; i++) {
		crBoneData *bone = &Bones[i];
		int length = strlen(bone->Name);
		if (length >= 3 && bone->Name[length - 1] == 'l' && bone->Name[length - 2] == '_') {
			char other[128];
			strcpy(other, bone->Name);
			bone->MirrorOffset = 0;
			other[length - 1] = 'r';
			for (int j = 0; j < BoneCount; j++) {
				crBoneData *mirror = &Bones[j];
				if (!strcmp(mirror->Name, other)) {
					int step = j > i ? -1 : 1;
					for (int k = j; k != i; k += step) {
						if (Bones[k].Dofs & DOF_TRANSLATE_X)
							bone->MirrorOffset -= step;
						if (Bones[k].Dofs & DOF_TRANSLATE_Y)
							bone->MirrorOffset -= step;
						if (Bones[k].Dofs & DOF_TRANSLATE_Z)
							bone->MirrorOffset -= step;
						if (Bones[k].Dofs & DOF_ROTATE_X)
							bone->MirrorOffset -= step;
						if (Bones[k].Dofs & DOF_ROTATE_Y)
							bone->MirrorOffset -= step;
						if (Bones[k].Dofs & DOF_ROTATE_Z)
							bone->MirrorOffset -= step;
					}
					mirror->MirrorOffset = -bone->MirrorOffset;
					bone->Mirror = mirror->Index;
					mirror->Mirror = bone->Index;
					break;
				}
			}
		}
	}
}
