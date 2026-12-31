// The code sits after skeldata.cpp in the exe. The file name is ours.
#include "cranimation/bone.h"
#include "core/output.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include <string.h>

// 0x005DEEB0
crBone::crBone()
{
	Unknown30.Zero();
	Local.Identity();
	Global = 0;
}

// 0x005DEEF0
crBoneData::crBoneData()
{
	strcpy(Name, "default");
	Parent = 0;
	Next = 0;
	Child = 0;
	Offset.Zero();
	Position.Zero();
	Unknown5C = 0;
	Index = 0;
	Mirror = -1;
	RotateMin.Set(-PI, -PI, -PI);
	RotateMax.Set(PI, PI, PI);
}

// 0x005DEF60
void crBoneData::AddChild(crBoneData *child)
{
	if (child)
		child->Parent = this;
	if (!Child)
		Child = child;
	else {
		crBoneData *last = Child;
		while (last->Next)
			last = last->Next;
		last->Next = child;
	}
}

// 0x005DEF90
bool crBoneData::Load_v100(datBaseTokenizer &tokenizer, crBoneData *&next, int &index)
{
	Index = index;
	tokenizer.GetToken(Name, sizeof(Name));
	RotateCount = ScaleCount = TranslateCount = 0;
	if (!stricmp(Name, "root")) {
		Dofs = DOF_ROTATE | DOF_TRANSLATE;
		RotateCount = 3;
		TranslateCount = 3;
	} else {
		Dofs = DOF_ROTATE | DOF_UNLIMITED;
		RotateCount = 3;
	}

	tokenizer.MatchToken("{");
	tokenizer.MatchVector("offset", Offset);
	if (tokenizer.CheckToken("rotmin"))
		tokenizer.GetVector(RotateMin);
	if (tokenizer.CheckToken("rotmax"))
		tokenizer.GetVector(RotateMax);

	char token[128];
	tokenizer.GetToken(token, sizeof(token));
	while (!strcmp(token, "bone")) {
		crBoneData *child = next++;
		AddChild(child);
		index++;
		child->Load_v100(tokenizer, next, index);
		tokenizer.GetToken(token, sizeof(token));
	}
	if (!strcmp(token, "}"))
		return true;
	Errorf("crBoneData:Load_v100() - error in file");
	return false;
}

// Reads what follows the name of one axis. Returns whether the bone can move along it.
// 0x005DF100
bool ReadDof(datBaseTokenizer &tokenizer, int &dofs, int dof, int limitDof, float &value, float &min, float &max)
{
	bool free = true;
	dofs |= dof;
	if (tokenizer.CheckIToken("lock")) {
		dofs &= ~dof;
		free = false;
		value = tokenizer.GetFloat();
	}
	if (tokenizer.CheckIToken("limit")) {
		dofs |= limitDof;
		min = tokenizer.GetFloat();
		max = tokenizer.GetFloat();
	}
	return free;
}

// 0x005DF180
int ReadLockedDof(datBaseTokenizer &tokenizer, int &dofs, int dof)
{
	dofs &= ~dof;
	return tokenizer.GetInt();
}

// 0x005DF4E0
crBoneData::crBoneData(datResource &resource)
{
	resource.Place(Next);
	resource.Place(Child);
	resource.Place(Parent);
}
