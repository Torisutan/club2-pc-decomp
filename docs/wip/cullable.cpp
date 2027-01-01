// 12 lines: only the way the distance is copied to its local differs (fld/fstp in the exe, mov in ours), and the edx/eax after it.
// The result is a bool (false : true, 16 lines with 0 : 1). About 35 variants: inline functions with the distance as parameter are not
// expanded here, += and Dist2 change nothing.
// 0x00517220
void mcCullable::UpdateLod()
{
	if (Unknown006C2618) {
		Lod = 0;
		return;
	}
	float distance = Type->Manager->LodDistance;
	const Vector3 &center = GetCenter();
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	float dx = center.x - camera.x;
	float dy = center.y - camera.y;
	float dz = center.z - camera.z;
	float range = GetRadius() + distance;
	Lod = dx * dx + dy * dy + dz * dz < range * range ? false : true;
}

// 9 variants: the exe tests the pass again after the call of DrawRoadLights (cmp edi, 1), ours knows it already.
// Another 2 (switch, nested test): the same 6 lines or more.
// Round 10: an inline for the road lights: no change; GLOWS tested first: 9 lines.
// 0x00517660
void mcCullableManager::DrawAll()
{
	int pass = PASS_REFLECTION;
	if (LEVEL->EnvMap)
		LEVEL->EnvMap->Update();
	SetDefaultState();
	for (; pass != PASS_END; pass <<= 1) {
		if (pass == PASS_REFLECTION) {
			if (!PCOptions.GetReflections())
				pass = 2;
		} else if (pass == PASS_SHADOW) {
			if (!PCOptions.GetShadows())
				pass = 0x20;
		}
		gfxRenderState::SetAlphaRef(0);
		gfxRenderState::SetAlphaCompare(gfxCompareGreater);

		mcCullableManager *manager = Managers;
		if (pass == PASS_REFLECTION)
			LEVEL->Skyhat.DrawSky(*LEVEL->Camera);
		if (pass != PASS_REFLECTION || CurrentRace.NumViews == 1) {
			while (manager) {
				if (manager->Enabled && (manager->Passes & pass)) {
					manager->Begin(pass);
					manager->Draw(pass);
					manager->End(pass);
				}
				manager = manager->Next;
			}
		}
		if (pass == PASS_REFLECTION && GLOWS)
			GLOWS->DrawRoadLights();

		if (pass == PASS_REFLECTION) {
			LEVEL->Skyhat.DrawClouds(*LEVEL->Camera);
			// What is drawn after this is in front of the reflections.
			gfxRenderState::SetZWriteEnable(true);
			gfxRenderState::SetColorWrite(false, false);
			gfxPipeline::Clear(gfxPipeline::CLEAR_Z, 0xffff0000, 1.0f, 0);
			gfxRenderState::SetColorWrite(true, false);
		} else if (pass == PASS_ENVMAP && LEVEL->EnvMap) {
			LEVEL->EnvMap->DrawLights();
			LEVEL->EnvMap->FUN_005c3560();
			LEVEL->EnvMap->RestoreFog();
		}
	}
}
