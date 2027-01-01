// Not exact yet, from src/age/cranimation/bone.cpp. ReadDof and ReadLockedDof are there.
#include "cranimation/bone.h"
#include "core/output.h"
#include "data/tokenizer.h"
#include <string.h>

// In src/age/cranimation/bone.cpp.
bool ReadDof(datBaseTokenizer &tokenizer, int &dofs, int dof, int limitDof, float &value, float &min, float &max);
int ReadLockedDof(datBaseTokenizer &tokenizer, int &dofs, int dof);

// The same instructions as retail but for the merged tails: of the three calls for one kind of axis retail keeps the last, this keeps
// the first. The order of the sum of the counts and the form of the loop do not change that (6 variants).
// Round 10: 5 more (else if from the start, x = x + ..., braces, a local for the sum): all the same 198 lines.
// 0x005DF1A0
bool crBoneData::Load_v101(datBaseTokenizer &tokenizer, crBoneData *&next, int &index)
{
	Index = index;
	tokenizer.GetToken(Name, sizeof(Name));
	tokenizer.MatchToken("{");
	Offset.Zero();
	if (tokenizer.CheckIToken("offset"))
		tokenizer.GetVector(Offset);
	Dofs = DOF_VISIBILITY;
	RotateCount = ScaleCount = TranslateCount = 0;

	char token[128];
	float unused;
	while (true) {
		tokenizer.GetToken(token, sizeof(token));
		if (!strncmp(token, "bone", 4)) {
			crBoneData *child = next++;
			AddChild(child);
			index++;
			child->Load_v101(tokenizer, next, index);
			continue;
		}
		if (!stricmp(token, "}"))
			break;
		if (!stricmp(token, "rotX"))
			RotateCount += ReadDof(tokenizer, Dofs, DOF_ROTATE_X, DOF_LIMIT_ROTATE_X, unused, RotateMin.x, RotateMax.x);
		else if (!stricmp(token, "rotY"))
			RotateCount += ReadDof(tokenizer, Dofs, DOF_ROTATE_Y, DOF_LIMIT_ROTATE_Y, unused, RotateMin.y, RotateMax.y);
		else if (!stricmp(token, "rotZ"))
			RotateCount += ReadDof(tokenizer, Dofs, DOF_ROTATE_Z, DOF_LIMIT_ROTATE_Z, unused, RotateMin.z, RotateMax.z);
		else if (!stricmp(token, "transX"))
			TranslateCount += ReadDof(tokenizer, Dofs, DOF_TRANSLATE_X, DOF_LIMIT_TRANSLATE_X, Offset.x, unused, unused);
		else if (!stricmp(token, "transY"))
			TranslateCount += ReadDof(tokenizer, Dofs, DOF_TRANSLATE_Y, DOF_LIMIT_TRANSLATE_Y, Offset.y, unused, unused);
		else if (!stricmp(token, "transZ"))
			TranslateCount += ReadDof(tokenizer, Dofs, DOF_TRANSLATE_Z, DOF_LIMIT_TRANSLATE_Z, Offset.z, unused, unused);
		else if (!stricmp(token, "scaleX"))
			ScaleCount += ReadDof(tokenizer, Dofs, DOF_SCALE_X, DOF_LIMIT_SCALE_X, unused, unused, unused);
		else if (!stricmp(token, "scaleY"))
			ScaleCount += ReadDof(tokenizer, Dofs, DOF_SCALE_Y, DOF_LIMIT_SCALE_Y, unused, unused, unused);
		else if (!stricmp(token, "scaleZ"))
			ScaleCount += ReadDof(tokenizer, Dofs, DOF_SCALE_Z, DOF_LIMIT_SCALE_Z, unused, unused, unused);
		else if (!stricmp(token, "visibility"))
			ReadLockedDof(tokenizer, Dofs, DOF_VISIBILITY);
		if (RotateCount + TranslateCount + ScaleCount == 0)
			Errorf("crBoneData:Load_v101(): Name is %s, buffer is %s - error in file", Name, token);
	}
	if (Dofs == DOF_ROTATE)
		Dofs = DOF_ROTATE | DOF_UNLIMITED;
	return true;
}
