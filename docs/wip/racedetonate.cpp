// Parts of src/mcgame/racedetonate.cpp that are not exact yet. They were tested at their places in that file. DrawDamage needs gfx/vgl.h.
// ResetCarsLocal needs mcgame/playercamera.h. It is after EndRound, DrawDamage after DrawNames.

// DrawDamage: the same instructions but in one place: for bar.z our code loads camera.a.z and multiplies it with health, which stays
// on the FPU stack for a moment; retail multiplies health itself with it.
// 0x0048DA60
void mcRaceDetonate::DrawDamage()
{
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	if (!Carrier)
		return;
	if (Carrier->GetCar()->Player == PLAYERMGR->GetCurrent() && !Carrier->GetCar()->IsOpponent)
		return;
	if (Carrier->GetCar()->Pickups->GetActivePowerup() == mcCarPickups::PowerupStealthMode)
		return;
	mcCar *car = Carrier->GetCar();
	float damage = car->GetDamage()->GetDamage();
	float maxDamage = car->GetDamage()->GetMaxDamage();
	Vector3 position;
	position.Set(car->Matrix.d);
	gfxRenderState::SetWorld(M34_IDENTITY);
	const Matrix44 &camera = gfxRenderState::GetCamera();
	Vector3 side(camera.a.x, camera.a.y, camera.a.z);
	Vector3 up(camera.b.x * 0.1f, camera.b.y * 0.1f, camera.b.z * 0.1f);
	float health = (1.0f - damage / maxDamage) * 2.0f;
	Vector3 bar(camera.a.x * health, camera.a.y * health, camera.a.z * health);
	if (damage > maxDamage)
		bar.Scale(0.0f);
	position.y += 3.0f;

	vglBegin(gfxTriangleStrip, 4);
	vglColor4f(1.0f, 0.0f, 0.0f, 1.0f);
	Vector3 corner;
	corner = position - side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position + side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position + side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	vglEnd();

	vglBegin(gfxTriangleStrip, 4);
	vglColor4f(0.0f, 1.0f, 0.0f, 1.0f);
	corner = position - side + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side + bar + up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	corner = position - side + bar - up;
	vgl_VERTEX_VCT1(corner.x, corner.y, corner.z);
	vglEnd();
}

// ResetCarsLocal: the same instructions, in another order in one place: retail loads StartPosition.y, z and w earlier, before the
// value of Powerup is stored. The type of start (members, Set, constructor, =) and its place made no difference.
// 0x0048E800
void mcRaceDetonate::ResetCarsLocal()
{
	for (int i = 0; i < RACERS->Count; i++) {
		mcRacer *racer = RACERS->Racers[i];
		if (!racer)
			continue;
		mcCar *car = racer->GetCar();
		if (car->GetSim()->Mode == vehCarSim::MODE_UNKNOWN1)
			continue;
		// These survive the reset.
		int charges = car->GetSim()->Nitro->Charges;
		int powerup = car->Pickups->Powerup;
		const Matrix34 &matrix = ResetMatrices[i];
		Vector4 start = racer->StartPosition;
		Vector3 eulers = matrix.GetEulers("zxy");
		Vector4 position;
		position.x = matrix.d.x;
		position.y = matrix.d.y;
		position.z = matrix.d.z;
		position.w = eulers.y;
		racer->SetStartPosition(position);
		racer->Reset();
		car->GetSim()->Nitro->Charges = charges;
		car->Pickups->TakePowerup(powerup, 0, false);
		racer->SetStartPosition(start);
		Printf("mcRaceDetonate::ResetCarsLocal %d\n", i);
		if (i < PLAYERMGR->GetNumPlayers()) {
			PLAYERMGR->GetPlayer(i)->StartHandOfGod();
			if (PLAYERMGR->GetPlayer(i)->GetCamera())
				PLAYERMGR->GetPlayer(i)->GetCamera()->Reset();
		}
	}
	if (CurrentRace.Unknown159) {
		mcPlayer *local = PLAYERMGR->GetPlayer(CurrentRace.Unknown15C);
		if (local->Hud->IsChatActive())
			local->Hud->SetChatActive(false);
		if (GAMESTATE->PausedLocally) {
			GAMESTATE->Post(mcGameStateBase::REQUEST_RESUME);
			PLAYERMGR->EnableInput(true, true);
			PAUSEMENU->CloseAllBut(0);
		}
	}
	WaitForNet = false;
}
