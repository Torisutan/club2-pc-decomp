// Functions of src/age/cranimation/ragdollmgr.c that are not exact yet.

// Only registers differ.
// Round 7 (6 variants): this is in ebx in retail, in edi here. With the comparison of GetNumBounds the other way round the registers
// are right, but then the two calls are swapped (11 lines).
// 0x0057DD50
crRagdollType *crRagdollMgr::AddType(const char *name, const crSkeletonData *skeleton)
{
	crRagdollType *type = 0;
	for (int i = 0; i < TypeCount; i++) {
		if (!Types[i].IsUsed()) {
			type = &Types[i];
			break;
		}
	}
	if (!type || !type->Load(skeleton, name))
		return 0;
	if (Ragdolls && (type->GetNumBounds() > Ragdolls[0].GetNumBounds() || type->Body.NumLinks > Ragdolls[0].InertialCS->MaxLinks)) {
		Warningf("crRagdollMgr::AddType failed to add %s because InitRagdolls was called too early", name);
		return 0;
	}
	type->AddRef();
	return type;
}
