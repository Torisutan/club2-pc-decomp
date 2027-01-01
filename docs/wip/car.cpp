// 0x004D1740: about 10 variants, the registers in the condition with the pause menu differ (retail loads RACEMGR before
// GAMESTATE).
// Round 7: 4 more variants; 28 lines differ. Round 8: 2 more (race before the test of IsOpponent, the pause in a local); 24 lines differ.
// 0x004D1740
void mcCar::Update()
{
	for (int i = 0; i < TrackCount; i++)
		UpdateTracks(Tracks[i], Sim->Wheels[i]);
	if (WheelPtx && SWPTX->Birth)
		WheelPtx->Update();
	if (GetSim()->AirGravity != 0.0f && !Sim->OnGround() && Stuck && Stuck->State == vehStuck::STATE_FREE)
		Sim->GetICS()->Force.y += Sim->GetICS()->Mass * (GetSim()->AirGravity * -9.8f);
	if (Timer)
		Timer->Update();
	if (Pickups)
		Pickups->Update();
	if (GetSim()->Mode != vehCarSim::MODE_NEUTRAL) {
		if (GetSim()->Mode == vehCarSim::MODE_UNKNOWN2) {
			bool stays = false;
			if (IsOpponent) {
				aiBrain *brain = OPPONENTMGR->GetOpponent(Player)->Brain;
				if (brain && brain->Type == aiBrain::TYPE_COP)
					stays = true;
			}
			if (GetDamage()->Unknown60 <= 0.0f && !stays) {
				GetSim()->SetMode(vehCarSim::MODE_DRIVE);
				Damage->Reset();
				if (Driver)
					Driver->Reset();
				if (Audio)
					Audio->Reset();
				if (Stuck)
					Stuck->Reset();
				if (Gyro)
					Gyro->Reset();
				if (Sim->Fluid->IsActive()) {
					if (!IsOpponent) {
						mcRaceBase *race = RACEMGR->Race;
						if (!GAMESTATE->SimulationPaused && CurrentRace.NumViews < 2 && !IsDropRace(race->Type) && !NETMGR->IsActive() &&
							!race->Players[Player].Finished) {
							PAUSEMENU->Unknown62 = true;
							GAMESTATE->Post(mcGameStateBase::REQUEST_PAUSE_SIMULATION);
							PAUSEMENU->OpenPause(Player);
						} else {
							GetSim()->vehChassis::Reset();
						}
					} else {
						OPPONENTMGR->GetOpponent(Player)->Respawn();
					}
				} else {
					Matrix34 matrix;
					matrix.b.Set(YAXIS);
					matrix.a.Cross(GetSim()->Direction, matrix.b);
					matrix.a.Normalize();
					matrix.c.Cross(matrix.a, matrix.b);
					matrix.c.Normalize();
					phInertialCS *ics = Sim->GetICS();
					matrix.d.Set(ics->Matrix.d);
					ics->SetMatrix(matrix);
					GetSim()->StandUp();
				}
				Sim->Aero->Scale = 1.0f;
				Sim->Fluid->Reset();
				GetSim()->ProbeFlags |= 1;
			}
		} else if (GetSim()->Mode == vehCarSim::MODE_WIPEOUT) {
			if (GetDamage()->Unknown60 <= 0.0f) {
				GetSim()->SetMode(vehCarSim::MODE_DRIVE);
				if (Driver)
					Driver->Reset();
				if (Stuck)
					Stuck->Reset();
				if (Gyro)
					Gyro->Reset();
				Matrix34 matrix;
				matrix.b.Set(YAXIS);
				matrix.a.Cross(GetSim()->Direction, matrix.b);
				matrix.a.Normalize();
				matrix.c.Cross(matrix.a, matrix.b);
				matrix.c.Normalize();
				phInertialCS *ics = Sim->GetICS();
				matrix.d.Set(ics->Matrix.d);
				ics->SetMatrix(matrix);
				GetSim()->StandUp();
				Sim->Aero->Scale = 1.0f;
			}
		} else if (GetSim()->Mode == vehCarSim::MODE_DRIVE) {
			if (GetDamage()->Damage < GetDamage()->MaxDamage && GetSim()->IsBike() && Sim->GetICS()->Matrix.b.y < 0.3f) {
				GetSim()->SetMode(vehCarSim::MODE_WIPEOUT);
				if (Driver)
					Driver->Virtual2C(0);
				GetDamage()->Unknown60 = GetDamage()->WipeoutDelay;
				Displayf("mcCar::Update() -- WIPEOUT because of orientation");
			}
		}
	}
	if ((Input->Flags & mcInput::FLAG_HORN) && CarWeapons)
		GetModel()->FireMissile(false);
	if ((Input->Flags & mcInput::FLAG_HEADLIGHTS) && CarWeapons) {
		GetAudio()->GunFires = true;
		GetModel()->FireGuns(false);
	}
}

// 0x004D1D40: 9 variants, retail sets the collider to 0 without a car simulation and tests it again.
// Round 7: 3 more variants; 2 lines differ.
// Round 9: 5 variants, also with an inline that returns 0 without a simulation: the compiler always removes that path.
// 0x004D1D40
void mcCar::GetLocalVelocity(const Vector3 &position, Vector3 &velocity) const
{
	phInertialCS *ics;
	if (Sim && Sim->Collider && (ics = Sim->GetICS()) != 0)
		ics->GetLocalVelocity(position, velocity, 0);
	else
		velocity.Zero();
}
