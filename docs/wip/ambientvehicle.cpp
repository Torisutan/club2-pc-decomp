// Functions of src/mcai/ambientvehicle.cpp that are not exact yet.
#include "../../src/mcai/ambientvehicle.cpp"

#include "gfx/cubemap.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/viewport.h"
#include "mclevel/glows.h"
#include "mclevel/level.h"
#include "mclevel/light.h"
#include "mclevel/occluder.h"

// 10 variants. Retail walks the rails with a pointer to Flags and reloads the first rail in ecx; ours has the pointer at another member and the first rail in esi.
// 0x004EB6B0
bool aiAmbientVehicle::ChooseNextRail()
{
	unsigned short count = 0;
	NextRail = 0;
	aiRail *rails = RAILNETWORK->GetRails(Rail->EndNode, count);
	if (count > 0) {
		if (count == 1) {
			if (!(rails->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK)))
				NextRail = rails;
		} else {
			float mostRoom = -FLT_MAX;
			for (int i = 0; i < count; i++) {
				aiRail *rail = &rails[i];
				if (!(rail->Flags & (aiRail::FLAG_4 | aiRail::FLAG_SIDEWALK))) {
					float room = RAILNETWORK->GetRoad(rail->Road)->GetCapacity(rail);
					room -= rail->Occupied.Get();
					if (room > mostRoom) {
						mostRoom = room;
						NextRail = rail;
					}
				}
			}
			if (!NextRail) {
				if (count > 1)
					irand();
				NextRail = rails;
			}
		}
	}
	if (NextRail && Damage == DAMAGE_STOP)
		Damage = 0;
	return NextRail != 0;
}

// 10 variants. Only the y of CurveCubic adds the two directions in the other order, before the pops.
// 0x004EB7D0
void aiAmbientVehicle::SetCurve()
{
	const aiRailNode *start = RAILNETWORK->GetNode(Rail->StartNode);
	const aiRailNode *end = RAILNETWORK->GetNode(Rail->EndNode);
	CurveLength = Rail->Length * 0.1f;
	CurveStart = start->Position;
	CurveDirection = start->Direction;
	CurveDirection.Scale(CurveLength);

	Vector3 startDirection;
	Vector3 endDirection;
	startDirection.Scale(start->Direction, CurveLength);
	endDirection.Scale(end->Direction, CurveLength);
	CurveCubic.x = 2.0f * start->Position.x - 2.0f * end->Position.x + endDirection.x + startDirection.x;
	CurveCubic.y = 2.0f * start->Position.y - 2.0f * end->Position.y + endDirection.y + startDirection.y;
	CurveCubic.z = 2.0f * start->Position.z - 2.0f * end->Position.z + endDirection.z + startDirection.z;
	CurveQuadratic.x = 3.0f * end->Position.x - 3.0f * start->Position.x - 2.0f * startDirection.x - endDirection.x;
	CurveQuadratic.y = 3.0f * end->Position.y - 3.0f * start->Position.y - 2.0f * startDirection.y - endDirection.y;
	CurveQuadratic.z = 3.0f * end->Position.z - 3.0f * start->Position.z - 2.0f * startDirection.z - endDirection.z;
}

// 10 variants. Only the mov ecx, esi before the call of UpdateObstacleMatrix stands one instruction earlier in retail.
// 0x004EEEA0
void aiAmbientVehicle::PlaceMatrix()
{
	Matrix.b.Set(0.0f, 1.0f, 0.0f);
	Matrix.c = Direction;
	Matrix.c.Scale(-1.0f);
	Matrix.a.Cross(Direction, Matrix.b);
	Matrix.a.Normalize();
	Matrix.b.Cross(Matrix.c, Matrix.a);
	Matrix.d.AddScaled(Position, Direction, -Type->AxleOffset);
	UpdateObstacleMatrix();
	if (Trailer)
		SetTrailerMatrix(Matrix);
	LastMatrix.Set(Matrix);
}

// 9 variants. The factors of the last Cross are in the other order.
// 0x004EF340
const Matrix34 &aiAmbientVehicle::UpdateMatrix()
{
	Matrix.c = Direction;
	Matrix.c.Scale(-1.0f);
	Matrix.a.Cross(Direction, Matrix.b);
	float mag2 = Matrix.a.Mag2();
	if (mag2 > 0.0f) {
		if (mag2 < 1.0f)
			Matrix.a.InvScale(sqrtf(mag2));
	} else {
		Matrix.a.Set(1.0f, 0.0f, 0.0f);
	}
	Matrix.b.Cross(Matrix.c, Matrix.a);
	Matrix.d.AddScaled(Position, Direction, -Type->AxleOffset);
	UpdateObstacleMatrix();
	return GetObstacleMatrix();
}

// 6 variants. As UpdateMatrix, and Mag2 adds the squares in another order.
// 0x004EF4B0
void aiAmbientVehicle::UpdateTrailer()
{
	if (Trailer) {
		Matrix34 &matrix = Trailer->Inst.Matrix;
		Vector3 end;
		end.AddScaled(matrix.d, matrix.c, Type->AxleOffset * 2.0f);
		Vector3 direction;
		direction.Subtract(Matrix.d, end);
		direction.Normalize();
		matrix.c = direction;
		matrix.c.Scale(-1.0f);
		matrix.a.Cross(direction, Matrix.b);
		float mag2 = matrix.a.Mag2();
		if (mag2 > 0.0f) {
			if (mag2 < 1.0f)
				matrix.a.InvScale(sqrtf(mag2));
		} else {
			matrix.a.Set(1.0f, 0.0f, 0.0f);
		}
		matrix.b.Cross(matrix.c, matrix.a);
		matrix.d.Set(Matrix.d);
		BendBound();
	}
}

// 8 variants. Retail loads list before the zeros and compares Count and Size before it has the address of the array.
// 0x004EFDD0
void aiAmbientVehicle::Init(aiAmbientVehicleType *type, int list, int index)
{
	Type = type;
	Unlink();
	mcCullable::Type = type;
	if (Type->Kind == aiAmbientVehicleType::KIND_18WHEELER && ArchetypeIndex == -1)
		ArchetypeIndex = Type->AddInstance();
	else
		ArchetypeIndex = 0;
	SetArchetype(Type->Archetypes[ArchetypeIndex]);
	PHLEVEL->AddStaticObject(this, false);
	PHLEVEL->DisableObject(LevelIndex);
	if (Type->Kind == aiAmbientVehicleType::KIND_18WHEELER) {
#line 0x234
		Trailer = NEW aiAmbientTrailer;
		Trailer->MassShare = 0.5f;
	}
	OffsetX = 0.0f;
	OffsetZ = 0.0f;
	Type->Lists[list].Add(this);
}

// 3 variants. The copy of Direction: see DriveOnPath. The rest is the same.
// 0x004F0080
bool aiAmbientVehicle::DriveOnRail(bool &braking, float seconds)
{
	if (Speed == 0.0f && !Unknown07A) {
		braking = true;
		return true;
	}
	float distance = seconds * Speed;
	if (distance != 0.0f) {
		RailPart = distance * InvRailLength + RailPart;
		if (RailPart >= 1.0f) {
			RailPart -= 1.0f;
			if (LaneChange == 2) {
				LaneChange = 0;
				float invLength = 1.0f / (Rail->Length * 0.1f);
				RailPart = invLength * CurveLength * RailPart + LaneChangePart;
			} else {
				float invLength = 1.0f / (NextRail->Length * 0.1f);
				RailPart = invLength * CurveLength * RailPart;
				LeaveRail(Rail, Type);
				Rail = NextRail;
				EnterRail(Rail, Type);
				if (!ChooseNextRail()) {
					Stop();
					return false;
				}
			}
			SetCurve();
		}
	}
	Vector3 oldPosition = Position;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	GetFlatCurve(RailPart, Position, direction);
	if (!Unknown07A && Distance >= 2 && Rail->Flags & aiRail::FLAG_FLAT) {
		Position.y = RAILNETWORK->GetNode(Rail->EndNode)->Position.y;
		Matrix.b.Set(0.0f, 1.0f, 0.0f);
	} else if (Distance > 1 || !FindGround()) {
		Position.y = GetRailHeight(RailPart);
		Vector3 up;
		GetRailDirection(up);
		up.Cross(Matrix.a);
		up.Scale(-1.0f);
		Matrix.b.Lerp(0.5f, Matrix.b, up);
		Matrix.b.Normalize();
	}
	InvRailLength = direction.InvMag();
	direction.Scale(InvRailLength);
	distance = direction.Dot(Direction) * distance;
	if (Trailer)
		distance -= Type->AxleOffset;
	else
		distance -= Type->AxleOffset * 2.0f;
	Vector3 back = Direction;
	back.Scale(distance);
	back.Add(oldPosition);
	Direction = Position;
	Direction.Subtract(back);
	Direction.Normalize();
	if (Unknown07A) {
		FlattenDirection();
		direction = Direction;
	}
	SteerAngle = (int)(Clamp(Direction.CrossY(direction), -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	WaitTime = 0.0f;
	return true;
}

// 10 variants. Retail copies Direction before it computes distance, and stores distance.
// 0x004F04E0
void aiAmbientVehicle::DriveOnPath(float seconds)
{
	if (!Unknown078)
		return;
	mcControlledPath &path = RaceVehicle->Path;
	if (Speed == 0.0f && !Unknown07A)
		return;
	float distance = seconds * Speed;
	RailPart = distance * InvRailLength + RailPart;
	if (RailPart >= 1.0f) {
		RailPart = 0.0f;
		path.Next();
		if (path.IsAtEnd()) {
			Unknown078 = false;
			return;
		}
		SetReturnCurve(Position, Direction, path.GetTarget(), path.GetTargetDirection());
	}
	Vector3 oldPosition = Position;
	Vector3 direction(0.0f, 0.0f, 0.0f);
	GetFlatCurve(RailPart, Position, direction);
	FindGround();
	InvRailLength = direction.InvMag();
	direction.Scale(InvRailLength);
	distance = direction.Dot(Direction) * distance;
	if (Trailer)
		distance -= Type->AxleOffset;
	else
		distance -= Type->AxleOffset * 2.0f;
	Vector3 back = Direction;
	back.Scale(distance);
	back.Add(oldPosition);
	Direction = Position;
	Direction.Subtract(back);
	Direction.Normalize();
	SteerAngle = (int)(Clamp(Direction.CrossY(direction), -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	WaitTime = 0.0f;
}

// 9 variants. Retail keeps room on the FPU stack after the first GetBrakeSpeed.
// 0x004F0990
void aiAmbientVehicle::SetStartSpeed()
{
	const short &limit = RailPart > 0.5f ? NextRail->SpeedLimit : Rail->SpeedLimit;
	Speed = limit * 0.1f;
	aiObstacle *lists[9];
	Vector3 point;
	Vector3 direction;
	float distance = 0.0f;
	float width = 0.0f;
	GetWayAhead(distance, width, point, direction, lists);
	distance *= distance;
	FindObstacle(direction, width, lists, distance, distance);
	if (Obstacle) {
		float room = Position.Dist(Obstacle->GetObstacleMatrix().d) - (Type->GetFrontLength() + Unknown0069988C);
		if (room > 0.0f)
			Speed = GetBrakeSpeed(room, Unknown0069B664);
		else
			Speed = Unknown00699868 * 4.0f;
	} else {
		const aiRailNode *node = RAILNETWORK->GetNode(Rail->EndNode);
		if (node->Flags & aiRailNode::FLAG_WAIT) {
			Speed = GetBrakeSpeed(Position.Dist(node->Position) + 5.0f, Unknown0069B664);
			if (Speed < Unknown00699868)
				Speed = Unknown00699868 * 4.0f;
		}
	}
	float maxSpeed = Rail->SpeedLimit * Unknown00662C80 * 0.1f;
	if (maxSpeed < Speed)
		Speed = maxSpeed;
}

// 8 variants. backwards has the last place on the stack, and Mag2 adds the squares in another order.
// 0x004F0B80
void aiAmbientVehicle::ReleaseCollider()
{
	if (!Trailer) {
		Collider->Detach();
	} else {
		Collider->DetachTractor();
		if (Trailer->Collider) {
			Trailer->Collider->DetachTrailer();
			Trailer->Collider = 0;
		}
		Trailer->Joint.Reset();
	}
	Collider = 0;
	Speed = 0.0f;
	StraightenBound();
	PHLEVEL->EnableObject(StartLevelIndex, 0);
	PHLEVEL->UpdateObject(LevelIndex);
	Vector3 way;
	float backwards = Matrix.c.Dot(Direction);
	way.Subtract(Matrix.d, Position);
	Direction = Matrix.c;
	Direction.Scale(-1.0f);
	Position.AddScaled(Matrix.d, Direction, Type->AxleOffset);
	UpdateObstacleMatrix();
	if (way.Mag2() > 6.5f * 6.5f) {
		NextRail = 0;
		Wreck();
	}
	if (backwards > 0.45f) {
		NextRail = 0;
		Wreck();
	} else if (List != aiAmbientVehicleType::LIST_RACE) {
		ReturnToRail();
	} else if (RaceVehicle) {
		mcControlledPath *path = &RaceVehicle->Path;
		if (path && !path->IsAtEnd()) {
			RailPart = 0.0f;
			SetReturnCurve(Position, Direction, path->GetTarget(), path->GetTargetDirection());
		}
	}
}

// Exact as soon as the functions above are in the same file; without them the compiler gives distance another place on the stack.
// 0x004F1DA0
void aiAmbientVehicle::Update(float seconds)
{
	Lights &= LIGHT_BLINK;
	UpdateSmoke(seconds);
	if (Damage >= DAMAGE_STOP) {
		BlinkHazardLights();
		return;
	}
	aiObstacle *lists[9];
	Vector3 point;
	Vector3 direction;
	float distance = 0.0f;
	float width = 0.0f;
	GetWayAhead(distance, width, point, direction, lists);
	IsBlocked = false;
	float distance2 = distance * distance;
	FindObstacle(direction, width, lists, distance2, distance2);
	bool braking = false;
	UpdateBrakes(Obstacle, distance2, braking, seconds);
	if (Speed != 0.0f && !(Lights & LIGHT_BRAKE)) {
		float way = seconds * Speed;
		FrontWheelTurn = (FrontWheelTurn + (int)(way * Type->WheelSpin)) & 0x1ff;
	}
	if (List == aiAmbientVehicleType::LIST_RACE) {
		UpdatePathSpeed(braking, seconds);
		DriveOnPath(seconds);
	} else {
		UpdateRailSpeed(braking, seconds);
		if (!DriveOnRail(braking, seconds))
			return;
		UpdateLights(braking);
	}
	LastMatrix = Matrix;
	UpdateMatrix();
	UpdateTrailer();
	RAILNETWORK->Obstacles->Update(this);
	PHLEVEL->UpdateObject(LevelIndex);
}

// 10 variants. Only the address of WheelPositions[i]: retail adds the type first, then the index.
// 0x004F1250
void aiAmbientVehicle::UpdateCollider(float seconds)
{
	if (Distance >= 3) {
		ReleaseCollider();
		return;
	}
	UpdateSmoke(seconds);
	if (Rail) {
		if (Rail->Flags & aiRail::FLAG_TURN_LEFT)
			Lights |= LIGHT_LEFT;
		else if (Rail->Flags & aiRail::FLAG_TURN_RIGHT)
			Lights |= LIGHT_RIGHT;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_LEFT)
			Lights |= LIGHT_LEFT;
		else if (RailPart > 0.7f && NextRail && NextRail->Flags & aiRail::FLAG_TURN_RIGHT)
			Lights |= LIGHT_RIGHT;
	}
	if (aiAmbientTraffic::FadeIn(LightAlpha))
		Lights ^= LIGHT_BLINK;

	if (Collider->OwnSleep.IsReady()) {
		if (Matrix.b.y > 0.7f && Damage >= DAMAGE_WRECK)
			Lights |= LIGHT_LEFT | LIGHT_RIGHT;
		if (Matrix.b.y > 0.7f && Collider->GetNumUnusedWheels() == 0) {
			ReleaseCollider();
			return;
		}
	} else if (Collider->OwnSleep.IsAsleep()) {
		if (Matrix.b.y > 0.7f && Damage >= DAMAGE_WRECK)
			Lights |= LIGHT_LEFT | LIGHT_RIGHT;
	} else {
		RAILNETWORK->Obstacles->Update(this);
	}

	if (Collider->Time > 0.75f) {
		SetBrakeLight(true);
		SetSpeed(0.0f);
	}
	if (Speed != 0.0f) {
		float speed = Collider->InertialCS->Velocity.Mag();
		if (speed < 1.0f)
			Speed = 0.0f;
		else
			Approach(Speed, speed, 10.0f, seconds);
	}
	if (Speed != 0.0f && !(Lights & LIGHT_BRAKE)) {
		float way = seconds * Speed;
		FrontWheelTurn = (FrontWheelTurn + (int)(way * Type->WheelSpin)) & 0x1ff;
		if (Matrix.b.y < 0.0f) {
			Speed -= seconds * 0.3f;
			if (Speed < 0.0f)
				Speed = 0.0f;
		}
	}
	const aiAmbientCollider *collider = Collider;
	const Vector3 &back = collider->Matrix->c;
	const Vector3 &velocity = collider->InertialCS->Velocity;
	float forward = -velocity.Dot(back);
	float rearWay = forward * seconds;
	RearWheelTurn = (RearWheelTurn + (int)(rearWay * Type->WheelSpin)) & 0x1ff;

	// it steers to its side of the road when it brakes
	float angle = collider->Time - 0.75f;
	if (angle <= 0.0f)
		angle = collider->Time * 0.5235f;
	else
		angle = 0.5235f - angle * 0.43625f;
	if (Side)
		angle *= Side;
	else if (!(RAILNETWORK->Flags & aiRailNetwork::FLAG_LEFT_LANES))
		angle *= -1.0f;
	angle = -angle;
	if (!Side)
		angle += Direction.CrossY(Matrix.c) * 0.75f;
	SteerAngle = (int)(Clamp(angle, -PI * 0.25f, PI * 0.25f) * (256.0f / PI)) & 0x1ff;
	LastMatrix.Set(collider->LastMatrix);
	if (Trailer && Trailer->Collider)
		Trailer->Joint.Update();

	if (SWPTX->Birth) {
		for (int i = 0; i < 4; i++) {
			if (Collider->Wheels[i].IsSkidding) {
				Vector3 position = Type->WheelPositions[i];
				Matrix.Transform(position);
				Vector3 smokeVelocity;
				if (Collider->InertialCS)
					Collider->InertialCS->GetLocalVelocity(position, smokeVelocity, 0);
				else
					smokeVelocity.Zero();
				smokeVelocity.Scale(0.3f);
				TireSmoke->Position = position;
				TireSmoke->Velocity = smokeVelocity;
				TireSmoke->Birth(1);
			}
		}
	}
	UpdateObstacleMatrix();
}

// 10 variants. The first branch of the ramp has another order of the copies of ColorBirth, the rest is the same.
// 0x004ED7B0
void aiAmbientVehicle::CreateEffects()
{
	SmokeRule.Gravity = 4.0f;
	SmokeRule.Life = 2.0f;
	SmokeRule.Drag = 1.0f;
	SmokeRule.Radius = 0.02f;
	SmokeRule.DRadius = 0.015f;
	SmokeRule.Mass = 1.0f;
	SmokeRule.Color[0] = 0xe0;
	SmokeRule.Color[1] = 0xe0;
	SmokeRule.Color[2] = 0xff;
	SmokeRule.Color[3] = 0x40;
	SmokeRule.DAlpha = -1;
	SmokeRule.PositionVar = Vector3(0.2f, 0.2f, 0.2f);
	SmokeRule.VelocityVar = Vector3(0.9f, 0.9f, 0.9f);
	SmokeRule.DRotationVar = 1;

	BlackSmokeRule.Gravity = 2.0f;
	BlackSmokeRule.Life = 3.0f;
	BlackSmokeRule.Drag = 1.0f;
	BlackSmokeRule.Radius = 0.02f;
	BlackSmokeRule.DRadius = 0.02f;
	BlackSmokeRule.Mass = 1.0f;
	BlackSmokeRule.Color[0] = 0;
	BlackSmokeRule.Color[1] = 0;
	BlackSmokeRule.Color[2] = 10;
	BlackSmokeRule.Color[3] = 0x70;
	BlackSmokeRule.DAlpha = -1;
	BlackSmokeRule.PositionVar = Vector3(0.2f, 0.2f, 0.2f);
	BlackSmokeRule.VelocityVar = Vector3(0.9f, 0.9f, 0.9f);
	BlackSmokeRule.DRotationVar = 2;

#line 0xf8a
	Smoke = NEW fxParticles;
	Smoke->Init(0x80, 1, 1, 4, 0);
	Smoke->Unknown70 = 0.0f;
	Smoke->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), false);
#line 0xf8f
	BlackSmoke = NEW fxParticles;
	BlackSmoke->Init(0xa0, 1, 1, 4, 0);
	BlackSmoke->Unknown70 = 0.0f;
	BlackSmoke->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), false);

	TireSmoke = SWPTX->Add("tune/vehicle/ambientTireSmoke", 256);
	swPtxBirthRule *rule = TireSmoke->Rule;
	rule->SetTexture(gfxGetTexture("fx_smoke_particle", true, false), 1, 1);
	TireSmoke->Rule->parFileIO::Load();
	// it fades in before it goes to the last color
	for (int i = 0; i < swPtxBirthRule::KeyCount; i++) {
		float t = i * (1.0f / 127.0f);
		if (t < 0.1f) {
			rule = TireSmoke->Rule;
			Vector4 start = rule->GetColorBirth();
			start.w = 0.0f;
			Vector4 color;
			color.Lerp(t * 10.0f, start, rule->GetColorBirth());
			rule->Keys[i].Color = PackColor(color);
		} else {
			rule = TireSmoke->Rule;
			Vector4 color;
			color.Lerp((t - 0.1f) * (1.0f / 0.9f), rule->GetColorBirth(), rule->GetColorDeath());
			rule->Keys[i].Color = PackColor(color);
		}
	}
}

extern float SignalSize;                                 // 0x00662C74, our name, as the next five
extern Vector4 HeadRoadColor;                            // 0x00662C88, the light on the road
extern Vector4 TailRoadColor;                            // 0x00662C98
extern Vector4 BrakeRoadColor;                           // 0x00662CA8
extern Vector4 SignalColor;                              // 0x00662CB8
extern bool DrawMirrored;                                // 0x00662CD4, on a wet road, a guess
static Matrix34 World;                                   // 0x0069B5FC
static Matrix34 WheelTilt;                               // 0x0069B668

// 10 variants, tested in src/mcai/ambientvehicle.cpp before ForgetPlayer, with `inline` at GetLights0 to GetLights3: only there
// it is this close, because the compiler inlines some of their uses. Then only the time of eight stores differs: retail writes the
// 0 and 1 of WheelTilt as soon as the angle is known, ours a little later.
// 0x004ECB80
void aiAmbientVehicle::Draw(int pass)
{
	const Vector3 &center = GetCenter();
	Vector4 sphere(center.x, center.y, center.z, GetRadius());
	if (pass != 0x40) {
		if (pass == 0x20) {
			DrawLod = TRAFFIC->GetDistanceClass(center);
			float distance;
			gfxCullStatus status = gfxPipeline::m_Viewport->TestSphere(sphere, distance);
			if (distance > Unknown00699860 || status == gfxCulled)
				DrawLod += 3;
		}
		if (DrawLod >= 3)
			return;
	} else if (DrawLod > 3) {
		return;
	}
	mcOccluderSystem *occluders = OCCLUDERS;
	if (occluders->IsHidden(center, GetRadius())) {
		DrawLod += 3;
		return;
	}

	int i;
	switch (pass) {
	case 0x40:
		if (Lights & LIGHT_BLINK) {
			if (Lights & LIGHT_LEFT)
				GLOWS->AddLights(Type->Unknown4A8[1], Matrix, 2, Type->GetLights2(), SignalSize, SignalColor, true, true, true);
			if (Lights & LIGHT_RIGHT)
				GLOWS->AddLights(Type->Unknown4A8[1], Matrix, 2, Type->GetLights3(), SignalSize, SignalColor, true, true, true);
		}
		if (Type->GetLights1()) {
			const Matrix34 &matrix = Trailer ? Trailer->Inst.Matrix : Matrix;
			if (Lights & LIGHT_BRAKE)
				GLOWS->AddBrakeLights(matrix, Type->GetLights1(), 2);
			else
				GLOWS->AddTailLights(matrix, Type->GetLights1(), 2);
		}
		if (Type->GetLights0())
			GLOWS->AddHeadlights(Matrix, Type->GetLights0(), 2);
		for (i = 0; i < Type->NumSirens; i++) {
			Matrix34 siren, world;
			siren = Type->SirenMatrices[i];
			siren.RotateY(datTimeManager::GetElapsedTime() * 15.0f);
			world.Dot(siren, Matrix);
			GLOWS->AddGlow(world, Type->SirenColors[i], 1.0f, true, glowInstance::STAR | glowInstance::SOFT_GLOW, 0.0f, 0.0f, 0.0f);
		}
		break;

	case 0x20: {
		gfxRenderState::SetFog(true);
		if (SteerAngle != 0 && !Collider && DrawLod == 0) {
			// It leans to the outside of a curve.
			int angle = (int)(Clamp(SteerDirections[SteerAngle].x * Speed, -3.0f, 3.0f) * 5.0f) & 511;
			const Vector2 &lean = SteerDirections[angle];
			WheelTilt.c.Set(0.0f, 0.0f, 1.0f);
			WheelTilt.d.Set(0.0f, 0.0f, 0.0f);
			float up = 1.0f - (1.0f - lean.y) * 0.4f;
			float side = lean.x * 0.4f;
			WheelTilt.a.Set(up, -side, 0.0f);
			WheelTilt.b.Set(side, up, 0.0f);
			World.Dot(WheelTilt, Matrix);
		} else {
			World = Matrix;
		}
		gfxRenderState::SetWorld(World);
		Matrix34 body;
		body = World;
		mcLight::TurnOffAll();
		LEVEL->GetVehicleLight(Matrix.d);
		if (Type->Models[DrawLod]) {
			Type->SetTexture(TextureIndex);
			Type->Models[DrawLod]->Draw(Type->Models[DrawLod]->Shaders, 0);
		}
		if (Trailer && Type->TrailerModels[DrawLod]) {
			gfxRenderState::SetWorld(Trailer->Inst.Matrix);
			Type->TrailerModels[DrawLod]->Draw(Type->TrailerModels[DrawLod]->Shaders, 0);
		}

		if (DrawLod <= 1) {
			const Vector2 *frontTurn = 0;
			if (Collider)
				frontTurn = &SteerDirections[RearWheelTurn];
			const Vector2 *turn = &SteerDirections[FrontWheelTurn];
			const Vector2 *steer = &SteerDirections[SteerAngle];
			for (i = 0; i < Type->NumWheels; i++) {
				gfxModel *model = Type->WheelModels[DrawLod][i];
				if (!model)
					continue;
				if (Collider && Collider->Wheels[i].IsUnused && Trailer && Trailer->Collider && Trailer->Collider->Wheels[i].IsUnused)
					continue;
				World.a.Zero();
				World.a.x = i & 1 ? -1.0f : 1.0f;
				World.d = Type->WheelPositions[i];
				if (DrawLod == 0) {
					const Vector2 *wheel = i < 2 && frontTurn ? frontTurn : turn;
					World.b.Set(0.0f, wheel->y, -wheel->x);
					World.c.Set(0.0f, wheel->x, wheel->y);
					if (i < 2) {
						WheelTilt.a.Set(steer->y, 0.0f, -steer->x);
						WheelTilt.b.Set(0.0f, 1.0f, 0.0f);
						WheelTilt.c.Set(steer->x, 0.0f, steer->y);
						World.Dot3x3(WheelTilt);
					}
				} else {
					World.b.Set(0.0f, 1.0f, 0.0f);
					World.c.Set(0.0f, 0.0f, 1.0f);
				}
				if (Trailer && i >= Type->GetNumTractorWheels()) {
					if (Trailer->Collider)
						World.d.y += i > Type->NumWheels - 2 ? Trailer->Collider->Wheels[i - 2].Compression : Trailer->Collider->Wheels[i].Compression;
					World.Dot(Trailer->Inst.Matrix);
				} else {
					if (Collider)
						World.d.y += Collider->GetCompression(i);
					World.Dot(Matrix);
				}
				gfxRenderState::SetWorld(World);
				model->Draw(model->Shaders, 0);
			}
		}

		float y, w, z;
		gfxCubeMap::GetConstants(y, w, z);
		gfxCubeMap::SetConstants(0.0f, 0.0f, 0.0f);
		mcLight::TurnOffAll();
		if (Lights & LIGHT_BRAKE) {
			gfxRenderState::SetAmbient(0xffffffff);
		} else {
			Vector4 ambient;
			ambient.Lerp(0.5f, LEVEL->Conditions.AmbientLight, Vector4(1.0f, 1.0f, 1.0f, 1.0f));
			gfxRenderState::SetAmbient(PackColor(ambient.x, ambient.y, ambient.z, 1.0f));
		}
		gfxRenderState::SetWorld(body);
		for (i = 0; i < 4; i++) {
			if (i == 3)
				gfxRenderState::SetAmbient(0xffffffff);
			if (Type->Unknown5E4[i])
				Type->Unknown5E4[i]->Draw(Type->Unknown5E4[i]->Shaders, 0);
		}
		gfxCubeMap::SetConstants(y, w, z);
		break;
	}

	case 1: {
		float ground = 100000.0f;
		for (i = 0; i < Type->NumWheels; i++) {
			if (Collider && fabsf(Collider->Wheels[i].Compression - Type->GetSuspensionTravel()) < 0.5f)
				continue;
			Vector3 position;
			position = Type->WheelPositions[i];
			position.y = 0.0f;
			position.Dot(Matrix);
			if (position.y < ground)
				ground = position.y;
		}
		if (DrawLod == 0 && DrawMirrored) {
			gfxRenderState::SetBlendSet(gfxBlendNormal, 128);
			gfxRenderState::SetZTestEnable(true);
			gfxRenderState::SetZWriteEnable(true);
			gfxCullMode cull = gfxRenderState::GetCull();
			gfxRenderState::SetCull(gfxCullNone);
			Matrix34 mirrored;
			mirrored = Matrix;
			mirrored.b.Scale(-1.0f);
			mirrored.d = Matrix.d;
			mirrored.d.y = ground - (Matrix.d.y - ground);
			if (mirrored.d.y < gfxRenderState::GetCamera().d.y) {
				gfxRenderState::SetWorld(M34_IDENTITY);
				Type->SetTexture(TextureIndex);
				Type->Models[2]->Draw(mirrored);
				if (Type->TrailerModels[2])
					Type->TrailerModels[2]->Draw(mirrored);
			}
			gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
			gfxRenderState::SetZWriteEnable(false);
			gfxRenderState::SetCull(cull);
		}
		if (Lights & LIGHT_BLINK) {
			if (Lights & LIGHT_LEFT)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights2(), 1.0f, 10.0f, ground, SignalColor, true);
			if (Lights & LIGHT_RIGHT)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights3(), 1.0f, 10.0f, ground, SignalColor, true);
		}
		if (Type->GetLights1()) {
			const Matrix34 &matrix = Trailer ? Trailer->Inst.Matrix : Matrix;
			if (Lights & LIGHT_BRAKE)
				GLOWS->AddRoadLights(Type->Unknown4A8[0], matrix, 2, Type->GetLights1(), 1.0f, 10.0f, ground, BrakeRoadColor, true);
			else
				GLOWS->AddRoadLights(Type->Unknown4A8[0], matrix, 2, Type->GetLights1(), 1.0f, 10.0f, ground, TailRoadColor, true);
		}
		if (Type->GetLights0())
			GLOWS->AddRoadLights(Type->Unknown4A8[0], Matrix, 2, Type->GetLights0(), 1.0f, 10.0f, ground, HeadRoadColor, true);
		break;
	}
	}
}
