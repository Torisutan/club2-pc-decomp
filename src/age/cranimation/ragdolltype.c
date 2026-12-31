#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "cranimation/ragdolltype.h"
#include "ph/archmgr.h"

// LINK keeps one copy of this and the constructor of txtStringTable.
// 0x005E14F0
crRagdollBones::crRagdollBones()
{
	Matrices = 0;
	Bones = 0;
	Count = 0;
}

// 0x0057ECF0
crRagdollBones::~crRagdollBones()
{
	delete[] Matrices;
	delete[] Bones;
}

// 0x0057ED10
crRagdollType::crRagdollType()
{
	Archetype = 0;
	Skeleton = 0;
	Parts = 0;
	RootMatrix.Identity();
	Name[0] = 0;
	RefCount = 0;
	RootBone = -1;
}

// 0x0057ED70
void crRagdollType::SetName(const char *name)
{
	strncpy(Name, name, NAME_SIZE);
}

// 0x0057ED90
void crRagdollType::Release()
{
	RefCount--;
	if (RefCount == 0)
		SetName("");
}

// 0x0057EDB0
phBoundComposite *crRagdollType::GetBound() const
{
	return static_cast<phBoundComposite *>(Archetype->Bound);
}

// 0x0057EDC0
void crRagdollBones::Init(int count)
{
	Count = count;
#line 41
	Matrices = NEW Matrix34[count];
	Bones = NEW int[count];
}

// 0x0057FC30
void crRagdollType::Unload()
{
	SetName("");
	delete[] Parts;
	Parts = 0;
	Body.Kill();
	Bones.Kill();
}

// 0x0057FCB0
crRagdollType::~crRagdollType()
{
	if (Archetype) {
		Archetype->Release();
		Archetype = 0;
	}
	delete[] Parts;
	Name[0] = 0;
	Body.Kill();
}

// 0x0057FD20
bool crRagdollType::Load(const crSkeletonData *skeleton, const char *name)
{
	char filename[64];
	formatf(filename, sizeof(filename), "%s_ragdoll", name);
	Archetype = phArchetypeMgr::GetInstance()->GetArchetype(filename, false, 0, phArchetype::ARCHETYPE_PHYS);
	if (Archetype) {
		Archetype->AddRef();
		Skeleton = skeleton;
		strncpy(Name, name, NAME_SIZE);
		return LoadParts() ? true : false;
	}
	return false;
}
