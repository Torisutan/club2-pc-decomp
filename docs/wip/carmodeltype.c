// The loop that fills the missing lods keeps one more variable than retail, which gets the address from that of the next lines.
// The two casts give the or of the exe, comparing the pointers with 0 does not. 8 variants.
// 0x004E1B10
void mcCarModelType::LoadWheels(const char *folder, const char *name, bool highLods, bool all)
{
	char buffer[256];
	int wheel = 0;
	int count = CountPivots(name, "whl", 6);
	int i;
	for (i = 0; i < MaxWheels; i++) {
		if (wheel & 1 && count != 2) {
			Wheels[wheel][2] = Wheels[wheel - 1][2];
			if (Wheels[wheel][2])
				Wheels[wheel][2]->RefCount++;
			Wheels[wheel][1] = Wheels[wheel - 1][1];
			if (Wheels[wheel][1])
				Wheels[wheel][1]->RefCount++;
			Wheels[wheel][0] = Wheels[wheel - 1][0];
			if (Wheels[wheel][0])
				Wheels[wheel][0]->RefCount++;
			BrakeDiscs[wheel] = BrakeDiscs[wheel - 1];
			if (BrakeDiscs[wheel])
				BrakeDiscs[wheel]->RefCount++;
		} else {
			formatf(buffer, sizeof(buffer), "%s_whl%d_l", name, i);
			Wheels[wheel][2] = gfxGetModel(folder, buffer, 0, 0x112);
			formatf(buffer, sizeof(buffer), "%s_whl%d_m", name, i);
			Wheels[wheel][1] = gfxGetModel(folder, buffer, 0, 0x112);
			if (highLods || all || !((int)Wheels[wheel][2] | (int)Wheels[wheel][1])) {
				formatf(buffer, sizeof(buffer), "%s_whl%d_h", name, i);
				Wheels[wheel][0] = gfxGetModel(folder, buffer, 0, 0x112);
			}
			formatf(buffer, sizeof(buffer), "%s_brakedisc%d_h", name, i);
			BrakeDiscs[wheel] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
		}
		formatf(buffer, sizeof(buffer), "%s_hub%d_h", name, i);
		Hubs[wheel] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
		if (!((int)Wheels[wheel][0] | (int)Wheels[wheel][1] | (int)Wheels[wheel][2]))
			continue;
		wheel++;
	}
	for (i = 0; i < MaxWheels; i++) {
		for (int j = MaxLods - 2; j >= 0; j--) {
			if (!Wheels[i][j]) {
				Wheels[i][j] = Wheels[i][j + 1];
				if (Wheels[i][j])
					Wheels[i][j]->RefCount++;
			}
		}
		if (!Wheels[i][1]) {
			Wheels[i][1] = Wheels[i][0];
			if (Wheels[i][1])
				Wheels[i][1]->RefCount++;
		}
		if (!Wheels[i][2]) {
			Wheels[i][2] = Wheels[i][1];
			if (Wheels[i][2])
				Wheels[i][2]->RefCount++;
		}
		if (!Wheels[i][3]) {
			Wheels[i][3] = Wheels[i][2];
			if (Wheels[i][3])
				Wheels[i][3]->RefCount++;
		}
	}
	for (i = 0; i < MaxWheels; i++) {
		formatf(buffer, sizeof(buffer), "%s_shock%d_h", name, i);
		Shocks[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
	for (i = 0; i < MaxWheels; i++) {
		formatf(buffer, sizeof(buffer), "%s_arm%d_h", name, i);
		Arms[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
	for (i = 0; i < 2; i++) {
		formatf(buffer, sizeof(buffer), "%s_axle%d_h", name, i);
		Axles[i] = gfxGetModel(folder, buffer, gfxModel::Binary, 0x112);
	}
}

// Only the place of three mov ecx after the random angles differs: retail has them after the fstp of the angle before. 10 variants
// (order of the product, inline functions, a second vector).
// Round 7: about 18 more variants; 12 lines differ, 2 with casts of the angles to float, which is a trick.
// 0x004E1710
void mcCarModelType::UpdatePanel(int panel, const Matrix34 &matrix, const Vector3 &velocity)
{
	if (panel < 0 || panel > MaxPanels)
		return;
	int state = PanelStates[panel];
	if (state == PANEL_WHOLE || state == PANEL_DAMAGED) {
		if (Panels[panel].Detached == true && Panels[panel].Archetype) {
			if (Panels[panel].LevelIndex != phInst::NoLevelIndex) {
				PHLEVEL->DeleteObject(Panels[panel].LevelIndex);
				Panels[panel].LevelIndex = phInst::NoLevelIndex;
			}
			Panels[panel].Detached = false;
		}
	} else if (state == PANEL_OFF) {
		if (panel == PANEL_BUMPER_FRONT || panel == PANEL_BUMPER_BACK || panel == PANEL_HOOD || panel == PANEL_LEFT_FRONT ||
			panel == PANEL_RIGHT_FRONT) {
			if (Panels[panel].Detached)
				return;
			phArchetype *archetype = Panels[panel].Archetype;
			Panels[panel].Matrix.Set(matrix);
			if (!archetype)
				return;
			Panels[panel].Detached = true;
			Matrix34 rotation;
			rotation.Identity();
			Matrix34 pivot;
			pivot.Set(Panels[panel].Pivot);
			Vector3 v;
			v.Set(pivot.d.x * 6.0f, (pivot.d.y + 0.5f) * 6.0f, pivot.d.z * 6.0f);
			rotation.Set(matrix);
			rotation.d.Set(0.0f, 0.0f, 0.0f);
			rotation.Transform(v);
			v += velocity * 0.6f;
			pivot.d.x *= 1.5f;
			pivot.d.z *= 1.5f;
			Matrix34 world;
			world.Dot(pivot, matrix);
			Panels[panel].Inst->Matrix.Set(world);
			Panels[panel].Collider->Init(Panels[panel].Inst, &Panels[panel].InertialCS, &Panels[panel].Sleep);
			Panels[panel].InertialCS.Reset();
			archetype->SetGravityScale(2.0f);
			archetype->SetIncludeFlags(2, false);
			Panels[panel].InertialCS.Init(archetype->GetMass(), archetype->GetInvMass(), archetype->GetAngInertia(),
				archetype->GetInvAngInertia());
			Panels[panel].InertialCS.SetVelocity(v);
			v.x = Random.frand(5.0f);
			v.y = Random.frand(5.0f);
			v.z = Random.frand(5.0f);
			Panels[panel].InertialCS.SetAngVelocity(v);
			Panels[panel].InertialCS.AddAngImpulse(v);
			v.x = Random.frand(0.0f, 360.0f) * 0.01745f;
			v.y = Random.frand(0.0f, 360.0f) * 0.01745f;
			v.z = Random.frand(0.0f, 360.0f) * 0.01745f;
			Panels[panel].InertialCS.Rotate(v);
			Panels[panel].InertialCS.AddPitchAcceleration(Random.frand(2.0f, 5.0f));
			Panels[panel].Sleep.Init(&Panels[panel].InertialCS);
			Panels[panel].Inst->SetArchetype(archetype);
			Panels[panel].Collider->Init(Panels[panel].Inst, &Panels[panel].InertialCS, &Panels[panel].Sleep);
			if (PHLEVEL)
				Panels[panel].LevelIndex = PHLEVEL->AddActiveObject(Panels[panel].Collider, false);
		}
	}
}
