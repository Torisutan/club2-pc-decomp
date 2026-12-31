// phLevelSimple::Init at 0x0058E0F0, belongs in src/age/ph/levelSimple.cpp before 0x0058E4B0.
// Not exact: the behaviour is the same, but the loop over the active objects gets other registers (retail keeps zero in ebp and
// walks two pointers, to the object and to its own collider), and that moves the registers of the three loops before it.
#include "ph/levelSimple.h"
#include "core/new.h"
#include "core/output.h"
#include <string.h>

// 0x0058E0F0
void phLevelSimple::Init()
{
	phLevel::Init();
	AllocRooms();
	MaxObjects = MaxFixed + MaxStatic + MaxInactive + MaxActive;
#line 322
	States = NEW unsigned char[MaxObjects];
	Indices = NEW unsigned short[MaxObjects];
	FreeIndices = NEW unsigned short[MaxObjects];

	Fixed = NEW phLevelInst[MaxFixed];
	Static = NEW phLevelInst[MaxStatic];
	Inactive = NEW phLevelInst[MaxInactive];
	Active = NEW phLevelCollider[MaxActive];
	Moving = NEW unsigned short[MaxActive];
	IsMoving = NEW unsigned char[(MaxActive + 7) / 8];

	int i;
	for (i = 0; i < MaxObjects; i++) {
		FreeIndices[i] = i;
		States[i] = STATE_NONEXISTANT;
		Indices[i] = 0xffff;
	}
	NumObjects = 0;
	for (i = 0; i < MaxFixed; i++)
		ReleaseFixed(&Fixed[i]);
	NumFixed = 0;
	for (i = 0; i < MaxStatic; i++)
		ReleaseStatic(&Static[i]);
	NumStatic = 0;
	for (i = 0; i < MaxInactive; i++)
		ReleaseInactive(&Inactive[i]);
	NumInactive = 0;
	for (i = 0; i < MaxActive; i++)
		ReleaseActive(&Active[i]);
	NumActive = 0;
	NumAsleep = 0;
	NumMoving = 0;
	memset(IsMoving, 0, (MaxActive + 7) >> 3);
	NumRemovedActive = 0;
	NumRemovedInactive = 0;
	NumRemovedStatic = 0;
	NumRemovedFixed = 0;
	Unknown9C[0] = 0;
	Unknown9C[1] = 0;
	Unknown9C[2] = 0;
	Unknown9C[3] = 0;
	Unknown9C[4] = 0;
	Unknown9C[5] = 0;
	Unknown9C[6] = 0;
	Unknown9C[7] = 0;
	IsInitialized = true;
}

