// Parts of hudMap.cpp that do not match yet. Each comment says what differs. The counts hold with the functions
// at their places in src/mchud/hudMap.cpp: compiled alone, DrawFlags and DrawCheckpoints get another stack frame and order.
#include "mchud/hudMap.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcai/manager.h"
#include "mcgame/carmodel.h"
#include "mcgame/carpickups.h"
#include "mcgame/carsim.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racectf.h"
#include "mcgame/racedetonate.h"
#include "mcgame/racehookmen.h"
#include "mcgame/racemgr.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"
#include "vector/matrix44.h"
#include "vector/vector2.h"

void GetMapBounds(int city, Vector3 &min, Vector3 &max);

// The stack slots of min and max are the other way round (4 lines).
// 0x004A6150
void hudMap::Init(int player, hudHud *hud, int anchor)
{
	hudElement::Init(player, hud, anchor, "map");
	Vector3 min, max;
	GetMapBounds(CurrentRace.City, min, max);
	Left = max.x;
	Bottom = max.z;
	Right = min.x;
	Top = min.z;
	Width = min.x - max.x;
	Height = min.z - max.z;
	const char *name;
	switch (CurrentRace.City) {
	case mcRaceConfig::CITY_LA:
		name = "hud_map_la";
		break;
	case mcRaceConfig::CITY_PARIS:
		name = "hud_map_paris";
		break;
	default:
		Warningf("hudMap: no hud map defined for city %s.", CityNames[CurrentRace.City]);
	case mcRaceConfig::CITY_TOKYO:
		name = "hud_map_tokyo";
		break;
	}
	CityTexture = gfxGetTexture(name, false, false);
	if (!CityTexture)
		return;
	IconTexture = gfxGetTexture("hud_map_damage", false, false);
	Viewport = gfxPipeline::CreateViewport();
	UpdateViewport();
	SetReady(true);
}

// In Scale the exe loads the factor before y (2 lines). It is exact with the root written out for each of x, y and z in a Set, which
// nobody would write.
// What is outside of the round map goes to its border.
// 0x004A6B30
void hudMapLocal::ClampPosition(const Vector3 &position, const Vector3 &center, Vector3 &out)
{
	Vector3 delta(position.x - center.x, 0.0f, position.z - center.z);
	float aspect = Width / Height;
	float size = MapScreenSize;
	float radius = size / Shared->Tex.Width;
	radius *= Shared->BorderRadius;
	radius /= Zoom;
	radius = radius * (Width / size);
	out = position;
	float z = delta.z * aspect;
	float dist2 = z * z;
	dist2 += delta.x * delta.x;
	if (dist2 >= radius * radius) {
		delta.Normalize();
		float inverse = 1.0f / radius;
		float x = delta.x * inverse;
		z = delta.z * inverse * aspect;
		delta.Scale(sqrtf(1.0f / (x * x + z * z)));
		out = delta + center;
	}
	out.y = 0.0f;
}

// Two instructions stand one or two places later than in the exe: the multiplication by 0.5 for blink, and the load of this after the last
// loop. With race->Type in place of GetType() the registers differ.
// 0x004A85E0
void hudMap::DrawCheckpoints(const Matrix44 &view, const Matrix34 &player, bool all)
{
	mcRaceBase *race = RACEMGR->Race;
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	if (!race)
		return;
	int numCheckpoints = race->NumCheckpoints;
	if (!numCheckpoints)
		return;
	const mcPlayerProgress *progress = &race->Players[Player];
	gfxRenderState::SetCamera(view);
	gfxRenderState::SetTexture(IconTexture);
	if (FUN_0053d6f0(race->GetType())) {
		if (progress->Finished)
			return;
		const mcCheckpoint *next = 0;
		Matrix34 matrix;
		matrix.Identity();
		const mcCheckpoint *current = &race->Checkpoints[progress->Checkpoint % numCheckpoints];
		if (progress->LapsLeft >= 2)
			next = &race->Checkpoints[(progress->Checkpoint + 1) % numCheckpoints];
		else if (progress->Checkpoint + 1 < numCheckpoints)
			next = &race->Checkpoints[progress->Checkpoint + 1];
		if (all) {
			for (int i = 0; i < numCheckpoints; i++) {
				const mcCheckpoint *checkpoint = &race->Checkpoints[i];
				if (checkpoint != current && checkpoint != next) {
					matrix.d = checkpoint->Position;
					if (!progress->IsPassed(i)) {
						const Vector4 &color = progress->LapsLeft < 2 && i == numCheckpoints - 1 ? shared->LastCheckpointColor : shared->InactiveCheckointColor;
						const Vector4 &background = !checkpoint->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor;
						DrawCheckpoint(color, matrix, player, background);
					}
				}
			}
		}
		if (next) {
			const Vector4 &color = progress->LapsLeft < 2 && next == &race->Checkpoints[numCheckpoints - 1] ?
				shared->LastCheckpointColor : shared->SecondNextCheckointColor;
			matrix.d = next->Position;
			DrawCheckpoint(color, matrix, player, !next->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		}
		Vector4 color(progress->LapsLeft < 2 && current == &race->Checkpoints[numCheckpoints - 1] ?
			shared->LastCheckpointColor : shared->ActiveCheckointColor);
		Vector4 background(!current->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		float blink = (Abs(sinf(datTimeManager::GetElapsedTime() * shared->ActiveCheckpointBlinkSpeedModifier)) + 1.0f) * 0.5f;
		matrix.d = current->Position;
		color.w *= blink;
		background.w *= blink;
		DrawCheckpoint(color, matrix, player, background);
	} else if (FUN_0053d710(race->GetType()) || race->GetType() == 12) {
		if (progress->Finished)
			return;
		Matrix34 matrix;
		matrix.Identity();
		int i;
		for (i = 0; i < numCheckpoints - 1; i++) {
			const mcCheckpoint *checkpoint = &race->Checkpoints[i];
			matrix.d = checkpoint->Position;
			if (!progress->IsPassed(i))
				DrawCheckpoint(shared->ActiveCheckointColor, matrix, player,
					!checkpoint->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
		}
		const mcCheckpoint *last = &race->Checkpoints[numCheckpoints - 1];
		matrix.d = last->Position;
		DrawCheckpoint(shared->LastCheckpointColor, matrix, player, !last->DifferentHeight ? shared->RegularHeightBkgColor : shared->DifferentHeightBkgColor);
	}
}

// The copies of the four Vector3 are scheduled in another order (16 lines).
// 0x004A8A40
void hudMap::DrawFlags(const Matrix44 &view, const Vector2 &direction, const Matrix34 &player)
{
	const hudMapSharedAllTypes *shared = SharedAllTypes.operator->();
	mcRaceBase *race = RACEMGR->Race;
	if (!race)
		return;
	int type = race->Type;
	if (type != mcRaceConfig::TYPE_CTF && type != mcRaceConfig::TYPE_DETONATE)
		return;
	bool flag = false;
	bool visible = false;
	float blink = Abs(sinf(datTimeManager::GetElapsedTime() * shared->FlagBlinkSpeedModifier));
	Vector4 goalColor(shared->LastCheckpointColor);
	float opacity = blink * 0.4f + 0.6f;
	Matrix34 goal, matrix;
	goal.Identity();
	matrix.Identity();
	if (type == mcRaceConfig::TYPE_CTF) {
		mcRaceCTF *ctf = (mcRaceCTF *)race;
		goal.d = ctf->GoalPosition;
		if (ctf->FlagVisible) {
			matrix.d = ctf->FlagPosition;
			visible = true;
			flag = true;
		}
	} else if (type == mcRaceConfig::TYPE_DETONATE) {
		mcRaceDetonate *detonate = (mcRaceDetonate *)race;
		goal.d = detonate->GoalPosition;
		if (detonate->BombVisible) {
			matrix.d = detonate->BombPosition;
			visible = true;
			flag = false;
		}
	} else
		Quitf("hudMap::DrawFlags: Unsupported race type: %d", type);
	gfxRenderState::SetCamera(view);
	gfxRenderState::SetTexture(IconTexture);
	goalColor.w *= opacity;
	DrawCheckpoint(goalColor, goal, player, shared->RegularHeightBkgColor);
	if (visible) {
		Vector4 iconColor(shared->ActiveCheckointColor);
		Vector4 flagColor(shared->FlagColor);
		iconColor.Scale(blink);
		flagColor.Scale(1.0f - blink);
		iconColor.Add(flagColor);
		matrix.c.x = direction.x;
		matrix.c.z = direction.y;
		ClampPosition(matrix.d, player.d, matrix.d);
		if (flag)
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->FlagTexDef.Left, shared->FlagTexDef.Bottom, shared->FlagTexDef.Width, shared->FlagTexDef.Height);
		else
			DrawIcon(iconColor, matrix, GetFlagZoom(), shared->BombTexDef.Left, shared->BombTexDef.Bottom, shared->BombTexDef.Width, shared->BombTexDef.Height);
	}
}

// The cop branch: ebp and edi are swapped, and the exe loads SharedAllTypes once, before the test of the lights (18 lines).
// 0x004A90B0
void hudMap::DrawOpponents(const Matrix44 &view, const Vector2 &direction)
{
	int numOpponents = OPPONENTMGR->GetNumOpponents();
	mcRaceBase *race = RACEMGR->Race;
	const Matrix34 &player = GetPlayer(Player)->GetMatrix();
	int type = CurrentRace.RaceType;
	bool flagRace = type == mcRaceConfig::TYPE_CTF || type == mcRaceConfig::TYPE_DETONATE;
	int teams = CurrentRace.Teams;
	int carrier = -1;
	gfxRenderState::SetCamera(view);
	int i;
	for (i = 0; i < numOpponents; i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		if (opponent->Kind == aiOpponent::KIND_COP) {
			if (opponent->Unknown58->Virtual24()) {
				const mcCar *car = opponent->Car;
				DrawTriangle(car->GetModel()->UnknownA164 && car->GetModel()->IsLightOn(10) ? SharedAllTypes->CopColor1 : SharedAllTypes->CopColor2,
					car->Matrix, GetTriangleZoom());
			}
		} else {
			const aiUnknown58 *driver = opponent->Unknown58;
			if (flagRace && opponent->Car->Pickups->HasFlag)
				carrier = i;
			else if (driver->Hookman < 0) {
				if (flagRace && teams) {
					if (opponent->Team == 1)
						DrawRacer(opponent, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
					else
						DrawRacer(opponent, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
				} else
					DrawRacer(opponent, SharedAllTypes->OpponentColor, direction, player, false, false, false);
			}
		}
	}
	bool clamp = type == mcRaceConfig::TYPE_HOOKMEN || type == 3;
	for (i = 0; i < numOpponents; i++) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(i);
		int hookman = opponent->Unknown58->Hookman;
		if (hookman < 0)
			continue;
		if (opponent->Unknown58->Unknown08 == 2 && race->Type == mcRaceConfig::TYPE_HOOKMEN && ((mcRaceHookmen *)race)->Unknown10F0 &&
			opponent->Unknown58->FUN_004afa50())
			continue;
		const char *name = CityData[CurrentRace.City].HookmanNames[hookman];
		DrawRacer(opponent, SharedAllTypes->HookmanColor, direction, player, false, clamp, false);
		DrawName(opponent, SharedAllTypes->HookmanColor, direction, player, name, false, true);
	}
	if (carrier >= 0) {
		aiOpponent *opponent = OPPONENTMGR->GetOpponent(carrier);
		if (teams) {
			if (opponent->Team == 1)
				DrawRacer(opponent, SharedAllTypes->TeamRedIconColor, direction, player, false, false, false);
			else
				DrawRacer(opponent, SharedAllTypes->TeamBlueIconColor, direction, player, false, false, false);
		} else
			DrawRacer(opponent, SharedAllTypes->OpponentColor, direction, player, false, false, false);
	}
}
