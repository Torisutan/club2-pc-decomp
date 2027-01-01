// Not exact: two functions of src/mcgame/carSSTurbo.cpp, after the destructor.
#include "mcgame/carsim.h"
#include "cam/viewcs.h"
#include "data/timemgr.h"
#include "gfx/viewport.h"
#include "mceffects/slipstream.h"
#include "mceffects/turboblurx.h"
#include "mcgame/car.h"
#include "mcgame/mcdata.h"
#include "mcgame/playercamera.h"
#include "mcgame/playermgr.h"
#include "vector/mathutil.h"

#define MPS_TO_MPH 2.237f

// One instruction sits elsewhere: retail stores 0 in best before it loads MinSpeed, we store it after. The order of the first four
// statements, inlines, locals and the kind of comparison have been tried.
// Round 10: 9 variants (best after speed, no locals for speed or minSpeed, locals for the sim or the turbo): 21 lines or more.
// Round 11, about 35 variants: best = draft, strength in the variable of speed, other getters, helpers by reference: no change or worse.
// With the sim written out in the comparison the store is right, but then it is fcomp [mem] instead of fld and fcompp (9 lines).
// 0x004D4560
bool carSSTurbo::FindLeader(float &draft, mcCar *&leader)
{
	float best = 0.0f;
	leader = 0;
	float speed = Car->GetSim()->GetSpeed() * MPS_TO_MPH;
	float minSpeed = Car->GetSim()->SSTurbo->MinSpeed;
	if (speed < minSpeed) {
		draft = 0.0f;
		return false;
	}
	for (int i = 0; i < RACERS->Count; i++) {
		if (RACERS->Racers[i]) {
			mcCar *car = RACERS->Racers[i]->GetCar();
			if (car != Car) {
				float strength = GetDraft(car);
				if (strength > best && !car->GetSim()->IsBike()) {
					best = strength;
					leader = car;
				}
			}
		}
	}
	draft = best;
	if (best > 0.0f)
		return true;
	return false;
}

// Exact, but only as long as FindLeader is compiled in the same file before it.
// 0x004D4630
void carSSTurbo::Update()
{
	gfxViewport *viewport = 0;
	camViewCS *view = 0;
	if (Player != -1 && CurrentRace.Players[Player].View != -1) {
		view = GetPlayer(Player)->GetCamera()->View;
		viewport = GetPlayer(Player)->GetCamera()->Viewport;
	}
	mcCar *leader = 0;
	Draft = 0.0f;
	if (Active) {
		Charge -= datTimeManager::GetSeconds() * (1.0f / TurboUseTime);
		if (Charge <= 0.0f)
			Stop();

		vehCarSim *sim = Car->GetSim();
		float boost = powf(Charge, TurboBoostExp) * -TurboBoostAmount;
		Vector3 force;
		force.Scale(sim->GetInst()->Matrix.c, boost);
		force.Scale(sim->Throttle);
		force.Scale(sim->GetGroundContact());
		sim->GetICS()->AddAcceleration(force);

		if (viewport && view) {
			Blur = BlurStartAmount;
			if (ShowBlur && CurrentRace.Players[Player].View >= 0)
				mcTurboBlur::Instance->Amounts[CurrentRace.Players[Player].View] = 1.0f - Blur;
			if (FOV != TurboFOV)
				Approach(FOV, TurboFOV, TurboFOV / FovOutTime, datTimeManager::GetSeconds());
		}
	} else if (!(Car->GetSim()->Locked & vehCarSim::LOCKED_SLIPSTREAM)) {
		float draft = 1.0f;
		float falloff;
		if (Charged)
			falloff = 1.0f / ChargedFalloffTime;
		else
			falloff = 1.0f / TurboFalloffTime;
		if (!FindLeader(draft, leader) && !AlwaysCharge) {
			FullTime -= datTimeManager::GetSeconds();
			if (FullTime <= 0.0f) {
				float alpha = Effect->Alpha - 0.1f;
				if (alpha < 0.0f)
					alpha = 0.0f;
				Effect->SetAlpha(alpha);
				Charge -= datTimeManager::GetSeconds() * falloff;
				if (Car->GetSim()->GetSpeed() * MPS_TO_MPH < LoseChargeSpeed)
					Charge -= datTimeManager::GetSeconds() * falloff * 10.0f;
				if (Charge <= 0.0f)
					Stop();
			}
		} else {
			Draft = draft;
			if (AlwaysCharge) {
				draft = 1.0f;
				Effect->SetAlpha(1.0f);
			} else if (leader) {
				leader->GetSim()->SSTurbo->Effect->SetAlpha(draft);
				leader->GetSim()->SSTurbo->Follower = Car;
				Leader = leader;
			}
			float regenTime = TurboRegenTime;
			Charge += (1.0f / regenTime + falloff) * datTimeManager::GetSeconds() * draft;
			if (Charge >= 1.0f) {
				Charge = 1.0f;
				Charged = true;
				FullTime = StayFullTime;
			}
		}
		Leader = leader;
		if (viewport && view) {
			if (Blur != 1.0f) {
				Blur += (1.0f - Blur) * (1.0f / BlurOffTime) * datTimeManager::GetSeconds();
				if (CurrentRace.Players[Player].View >= 0)
					mcTurboBlur::Instance->Amounts[CurrentRace.Players[Player].View] = 1.0f - Blur;
			}
			if (FOV != NormalFOV)
				Approach(FOV, NormalFOV, TurboFOV / FovInTime, datTimeManager::GetSeconds());
		}
	}

	if (Player == -1 && PLAYERMGR->IsValid(0))
		Effect->Update(GetPlayer(0)->GetCar()->GetSim()->SSTurbo->Effect);
	else
		Effect->Update(0);
}
