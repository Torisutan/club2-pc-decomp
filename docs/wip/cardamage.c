#include "mcai/distance.h"
#include "input/forcefeedback.h"
#include "mcbanger/forcefield.h"
#include "mceffects/chunks.h"
#include "mcgame/carpickups.h"
#include "mcgame/carstuck.h"
#include "mcgame/control.h"
#include "mcgame/player.h"
#include "mcgame/playercamera.h"
#include "mcgame/racebase.h"
#include "ph/impact.h"
#include "vector/mathutil.h"
#include "vehicle/wheel.h"

// Round 8, 10 variants: the frame and the 885 instructions are right, 20 lines differ, all of them the order of the parts of a sum. First
// difference: in normal.Dot(Car->Matrix.b) retail adds z before y. The others: otherVelocity.Mag2() (retail z, y, x) and the distance to the
// force field. GetICS() for the velocity and otherVelocity before matrix put the rest right.
// Needs the headers mcai/distance.h,
// input/forcefeedback.h, mcbanger/forcefield.h, mceffects/chunks.h, mcgame/carpickups.h, mcgame/carstuck.h, mcgame/control.h,
// mcgame/player.h, mcgame/playercamera.h, mcgame/racebase.h, ph/impact.h, vector/mathutil.h and vehicle/wheel.h.
// Round 9: 9 variants: none below 20 lines.
// 0x004D0630
void mcCarDamage::Virtual28(phImpact *impact, phInst *inst)
{
	if (!(Damage < MaxDamage))
		return;
	Vector3 center = Sim->CenterOfMass;
	center.y = 0.001f;
	((vehCarSim *)Sim)->SetCenterOfMass(center);
	if (Car->Stuck)
		Car->Stuck->Impact(impact, inst);

	Vector3 position;
	phCollider *collider, *other;
	int part, otherPart;
	if (impact->ColliderA != Car->Sim->Collider && impact->GetInstA(-1) != Car) {
		collider = impact->ColliderB;
		other = impact->ColliderA;
		position.Set(impact->Contacts[0].PositionB);
		part = impact->Contacts[0].PartB;
		otherPart = impact->Contacts[0].PartA;
	} else {
		collider = impact->ColliderA;
		other = impact->ColliderB;
		position.Set(impact->Contacts[0].PositionA);
		part = impact->Contacts[0].PartA;
		otherPart = impact->Contacts[0].PartB;
	}
	int racer = -1;
	int otherRacer = -1;
	if (collider && (collider->Inst->Archetype->TypeFlags & 0xc00)) {
		racer = (collider->Inst->Flags >> 4) - 1;
		if (racer >= 0 && (collider->Inst->Archetype->TypeFlags & 0x400))
			racer |= 0x80;
	}
	if (other && (other->Inst->Archetype->TypeFlags & 0xc00)) {
		otherRacer = (other->Inst->Flags >> 4) - 1;
		if (otherRacer >= 0 && (other->Inst->Archetype->TypeFlags & 0x400))
			otherRacer |= 0x80;
		if (otherRacer >= 0 && otherRacer < CurrentRace.NumPlayers)
			Collisions |= 1 << otherRacer;
	}

	Vector3 velocity(0.0f, 0.0f, 0.0f);
	Vector3 otherVelocity(0.0f, 0.0f, 0.0f);
	Matrix34 matrix(Car->Matrix);
	if (collider && collider->InertialCS)
		collider->InertialCS->GetLocalVelocity(position, velocity, part);
	if (other && other->InertialCS)
		other->InertialCS->GetLocalVelocity(position, otherVelocity, otherPart);
	float speed = velocity.Mag();
	float groundY = -100000.0f;
	for (int i = 0; i < Car->Sim->WheelCount; i++) {
		if (Car->Sim->Wheels[i].OnGround) {
			groundY = Car->Sim->Wheels[i].ContactMatrix.d.y;
			break;
		}
	}
	Vector3 impulse = impact->GetTotalImpulse(Car);
	float force = impulse.Mag();

	static float forceDelay = 0.0f;                      // 0x006629F0
	if (force > 1000.0f && forceDelay <= 0.0f)
		forceDelay = 0.15f;
	if (forceDelay > 0.0f) {
		ioForceFeedback *device = FORCEFEEDBACK;
		forceDelay -= datTimeManager::GetSeconds();
		float strength = force * (1.0f / 30000.0f);
		if (device->IsConnected(SelectedStick))
			device->PlayFrontalCollision(0, (int)(strength * 10000.0f));
	}

	if (force > JoltThreshold && racer != -1 && !(racer & 0x80)) {
		mcPlayerCamera *camera = GetPlayer(racer)->GetCamera();
		for (int i = 0; i < mcPlayerCamera::NUM_CAMERAS; i++) {
			if (camera && camera->View->Current == camera->Cameras[i]) {
				camera->Cameras[i]->StartJolt();
				break;
			}
		}
		if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
			Car->GetFeedback()->Play(1);
		int numContacts = impact->NumContacts;
		for (int j = 0; j < numContacts; j++) {
			position = impact->Contacts[j].PositionA;
			CHUNKMGR->Add(30 / numContacts, 2.0f, position, Vector3(0.0f, 2.5f, 0.0f), Vector3(4.0f, 2.5f, 4.0f), 1.0f, 1.0f, 7);
		}
	}

	Vector3 normal = impact->Contacts[0].Normal;
	int count;
	for (count = 1; count < impact->NumContacts; count++)
		normal.Add(impact->Contacts[count].Normal);
	if (count > 1) {
		float length = normal.Mag();
		if (length > 0.001f)
			normal.Scale(1.0f / length);
		else
			normal = impact->Contacts[0].Normal;
	}

	int onGround = Sim->OnGround();
	vehCarSim *carSim = (vehCarSim *)Sim;
	if (carSim->LandingDampFactor > 1.0f) {
		const Vector3 &carUp = Car->Matrix.b;
		if (onGround > 0 && -normal.Dot(carUp) > 0.78525f)
			carSim->Aero->Scale = carSim->LandingDampFactor;
	}

	if (force > 30.0f) {
		if (matrix.b.y < 0.1f) {
			int sparks = (int)speed;
			if (sparks > 25)
				sparks = 25;
			int numContacts = impact->NumContacts;
			for (int i = 0; i < numContacts; i++) {
				position = impact->Contacts[i].PositionA;
				if (Car->Pickups->GetActivePowerup() != mcCarPickups::PowerupShield) {
					FUN_005052b0(sparks / numContacts, position, Vector3(velocity.x, velocity.y + 3.0f, velocity.z), RoofSparkVelVar,
						SparkStartColor, SparkEndColor, SparkLifeTime, position.y - velocity.y * datTimeManager::GetSeconds() * 2.0f, SparkSize);
				}
			}
		}

		Vector3 relative;
		if (other)
			relative = Sim->GetICS()->Velocity - other->InertialCS->Velocity;
		else
			relative = Sim->GetICS()->Velocity;
		float relativeSpeed = relative.Mag();
		if (relativeSpeed > 5.0f) {
			float slide = relative.Dot(normal) / relativeSpeed;
			float limit = normal.y > 0.5f ? 0.7f : 0.6f;
			mcCarAudio *audio = Car->GetAudio();
			if (slide < limit && slide > -limit) {
				if (audio)
					audio->Hit(force, true, true, false, -1);
				float energy = fabs(velocity.Mag2() - otherVelocity.Mag2()) * SparkEmitMod;
				velocity.Scale(0.8f);
				int sparks = (int)(energy * 0.01f);
				if (sparks > 50)
					sparks = 50;
				Vector3 velocityVar = SparkVelVar;
				if (LocalRandom.irand(10) == 0)
					velocityVar.Scale(2.0f);
				int numContacts = impact->NumContacts;
				for (int i = 0; i < numContacts; i++) {
					position = impact->Contacts[i].PositionA;
					if (Car->Pickups->GetActivePowerup() != mcCarPickups::PowerupShield) {
						FUN_005052b0(sparks / numContacts, position - velocity * datTimeManager::GetSeconds() * 2.0f, velocity,
							velocityVar, SparkStartColor, SparkEndColor, SparkLifeTime, groundY, SparkSize);
					}
				}
				if (Car->GetFeedback() && !GAMESTATE->PausedLocally)
					Car->GetFeedback()->Play(2);
			} else if (audio) {
				bool onRoof = false;
				if (matrix.b.y < 0.7f)
					onRoof = true;
				float ownSpeed = Sim->GetICS()->Velocity.Mag();
				if (ownSpeed - 0.000001f <= relativeSpeed && relativeSpeed <= ownSpeed + 0.000001f)
					audio->Hit(force, false, true, onRoof, otherRacer);
				else
					audio->Hit(force, false, false, onRoof, otherRacer);
			}
		}
	}

	if (Car->Pickups)
		Car->Pickups->Bump(force, impulse, otherRacer);
	bool isForceField = false;
	if (inst->GetType() == mcForceField::FORCE_FIELD) {
		isForceField = true;
		if (!((mcForceField *)inst)->UnknownFC)
			return;
		float distance = inst->Matrix.d.Dist(Car->Matrix.d);
		float strength = Clamp(1.0f - distance * 0.05f, 0.0f, 1.0f) * 3.2f;
		impulse.Normalize();
		impulse.Scale(GetMaxDamage() * GetScale(other) * strength);
	}
	if (NoDamage != true)
		Hit(position, impulse, other, true, isForceField);
}
