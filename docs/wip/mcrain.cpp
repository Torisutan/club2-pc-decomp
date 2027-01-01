// Functions of src/mceffects/mcrain.cpp that are not exact yet. The variables are in that file.
#include "../../src/mceffects/mcrain.cpp"

#include "mcgame/player.h"
#include "mcgame/playercamera.h"
#include "ph/archetype.h"
#include "ph/boundotgrid.h"
#include "ph/intersection.h"
#include "ph/level.h"
#include "ph/polygon.h"

// 22 lines of the comparison differ, 15 variants: in the exe the product with a.x comes before the counter of the random numbers is stored,
// and the first temporary vector shares its place with another one.
// 0x0050CE80
void mcRain::UpdateSplashes(const Vector3 &position, const Matrix34 &matrix, float speed, bool active, const Ground *grounds)
{
	Vector3 move;
	move.Scale(Wind, datTimeManager::GetSeconds());
	Vector3 wind;
	wind.Scale(move, 0.25f);
	float alphaStep = datTimeManager::GetSeconds() * SplashAlphaRate;
	if (!Covered && active) {
		float rate = SplashRate;
		rate /= CurrentRace.NumViews;
		for (int i = 0; i < datTimeManager::GetSeconds() * rate * Amount * 30.0f; i++) {
			float x = LocalRandom.frand(2.0f);
			float z = LocalRandom.frand(2.0f);
			Vector3 point = matrix.a * (x * EmitRadius) + matrix.c * (z * EmitRadius);
			bool found = false;
			point.Add(matrix.d);
			for (int j = 0; j < NumGrounds; j++) {
				if (grounds[j].Type == Ground::TYPE_TRIANGLE || grounds[j].Type == Ground::TYPE_QUAD) {
					float height;
					if (IsAboveGround(grounds[j], point, height) && height < 0.5f)
						found = true;
				}
			}
			if (found) {
				Splashes[NextSplash].Position = point;
				Splashes[NextSplash].Size = SplashStartSize;
				Splashes[NextSplash].Alpha = SplashStartAlpha;
				if (++NextSplash >= NumSplashes)
					NextSplash = 0;
			}
		}
	}
	for (int i = 0; i < NumSplashes; i++) {
		Splashes[i].Alpha += alphaStep;
		Splashes[i].Alpha = Clamp(Splashes[i].Alpha, 0.0f, 1.0f);
		Vector3 offset;
		matrix.Transform3x3(wind, offset);
		Splashes[i].Position += offset;
		Splashes[i].Size += (SplashEndSize - Splashes[i].Size) * SplashSizeRate;
	}
}

// 58 lines of 1,527 differ without stack offsets; the frame is right. Every block is there and in the right order. Different: 1. This calls the vector
// constructor iterator for grounds, the exe has no trace of a constructor. Triangles as structs, six vectors or a constructor of its own for Ground all
// keep the call; only a Ground without Vector3 in it loses it (tried with float [3][3], then the store of Type and the index of the loop move). For
// points an initializer list took the same call away. 2. The place of the store of hit at the start. About 20 variants. An original oddity: nothing sets
// rotation.d, but Transform adds it to Unknown5960.
// Round 10, 5 variants. First difference: retail copies camera.d and camera.c interleaved. In the loop over the drops retail computes
// position.y + 10.0f once before the loop and keeps it on the x87 stack; ours computes it each time, and as a named local it is spilled (298 lines).
// Retail has no constructor loop for grounds: with a plain struct for the corners (test only) ours has none either, but the rest stays (276).
// Limit reached.
// 0x0050DC50
void mcRain::Update(const Matrix34 *matrix)
{
	if (!Active)
		return;
	if (!GetPlayer(Player)->GetCamera()) {
		Errorf("mcRain::Update - no camera");
		return;
	}

	int count = (int)(Amount * EmitRate * datTimeManager::GetSeconds() * 30.0f);
	const Matrix34 &camera = GetPlayer(Player)->GetCamera()->GetMatrix();
	float speed = Speed / CameraVelocityMax;
	Vector3 position;
	position = camera.d;
	Vector3 direction;
	direction.Set(camera.c);
	Vector3 offset = direction * EmitRadius + direction * MoveForward * speed;
	position.Subtract(offset);
	float low = camera.d.y;
	if (position.y < low)
		position.y = low;
	if (!Unknown5981)
		position.Zero();

	// Is there a roof?
	bool hit = false;
	phSegment down;
	phSegment up;
	phIntersection intersection;
	down.Set(position + Vector3(0.0f, 20.0f, 0.0f), position);
	up.Set(position, position + Vector3(0.0f, 20.0f, 0.0f));
	Covered = false;
	int tries = 0;
	while (PHLEVEL->TestSegment(&down, &intersection, 0, 0x11) || PHLEVEL->TestSegment(&up, &intersection, 0, 0x11)) {
		hit = true;
		position.Subtract(direction * EmitRadius * 2.0f * 1.4f);
		down.Set(position + Vector3(0.0f, 20.0f, 0.0f), position);
		up.Set(position, position + Vector3(0.0f, 20.0f, 0.0f));
		if (tries > 2) {
			Covered = true;
			break;
		}
		tries++;
	}
	if (!Covered) {
		down.Set(camera.d, position);
		up.Set(position, camera.d);
		if (PHLEVEL->TestSegment(&down, &intersection, 0, 0x11) || PHLEVEL->TestSegment(&up, &intersection, 0, 0x11)) {
			Covered = true;
			hit = true;
		}
	}

	// The road under the middle and the corners of the rain
	Vector3 points[NumGrounds] = {
		position,
		Vector3(position.x - EmitRadius, position.y + 1.0f, position.z - EmitRadius),
		Vector3(position.x + EmitRadius, position.y + 1.0f, position.z - EmitRadius),
		Vector3(position.x - EmitRadius, position.y + 1.0f, position.z + EmitRadius),
		Vector3(position.x + EmitRadius, position.y + 1.0f, position.z + EmitRadius)
	};
	Ground grounds[NumGrounds];
	bool found = false;
	Matrix34 road;
	road.Identity3x3();
	road.d = position;
	for (int i = 0; i < NumGrounds; i++) {
		down.Set(points[i], points[i] - Vector3(0.0f, 20.0f, 0.0f));
		grounds[i].Type = Ground::TYPE_NONE;
		if (PHLEVEL->TestSegment(&down, &intersection, 0, 0x1f)) {
			phBound *bound = intersection.Inst->GetArchetype()->GetBound();
			if (i == 0) {
				road.d = intersection.Position;
				road.c = matrix->c;
				road.b = intersection.Normal;
				road.a.Cross(road.b, road.c);
				road.c.Cross(road.a, road.b);
			}
			phBoundPolygonal *polygonal = 0;
			if (bound->IsPolygonal(-1))
				polygonal = (phBoundPolygonal *)bound;
			else if (bound->GetType() == phBound::OTGRID)
				polygonal = ((phBoundOTGrid *)bound)->GetOctree(intersection.Part);
			if (polygonal) {
				phPolygon polygon = polygonal->Polygons[intersection.Index];
				if (!polygon.IsQuad()) {
					Vector3 v0;
					v0 = polygonal->Vertices[polygon.GetVertexIndex(0)];
					Vector3 v1;
					v1 = polygonal->Vertices[polygon.GetVertexIndex(1)];
					Vector3 v2;
					v2 = polygonal->Vertices[polygon.GetVertexIndex(2)];
					if (i == 0)
						found = true;
					grounds[i].Type = Ground::TYPE_TRIANGLE;
					grounds[i].Triangle1[0] = v0;
					grounds[i].Triangle1[1] = v1;
					grounds[i].Triangle1[2] = v2;
				} else {
					grounds[i].Triangle1[0] = polygonal->Vertices[polygon.GetVertexIndex(0)];
					grounds[i].Triangle1[1] = polygonal->Vertices[polygon.GetVertexIndex(1)];
					grounds[i].Triangle1[2] = polygonal->Vertices[polygon.GetVertexIndex(2)];
					grounds[i].Triangle2[0] = polygonal->Vertices[polygon.GetVertexIndex(0)];
					grounds[i].Triangle2[1] = polygonal->Vertices[polygon.GetVertexIndex(2)];
					grounds[i].Triangle2[2] = polygonal->Vertices[polygon.GetVertexIndex(3)];
					if (i == 0)
						found = true;
					grounds[i].Type = Ground::TYPE_QUAD;
				}
			}
		}
	}

	// The way that the drops fall, seen from the camera. An original bug: the rotation has no position, but it is added.
	Vector3 axis;
	axis = camera.a;
	Unknown5960.Set(0.0f, -1.0f, 0.0f);
	Matrix34 rotation;
	float angle = Unknown596C * (PI / 180.0f);
	rotation.MakeRotate(axis, -angle * speed);
	rotation.Transform(Unknown5960);

	if (!Covered) {
		for (int i = 0; i < count; i++) {
			float x = LocalRandom.frand(2.0f);
			Drops[NextDrop].Position.x = x * EmitRadius + position.x;
			Drops[NextDrop].Position.y = position.y + 10.0f;
			float z = LocalRandom.frand(2.0f);
			Drops[NextDrop].Position.z = z * EmitRadius + position.z;
			Drops[NextDrop].Velocity = Wind;
			Drops[NextDrop].Velocity.y -= EmitSpeed;
			Drops[NextDrop].Velocity.x += LocalRandom.frand(2.0f) * RandVel.x;
			Drops[NextDrop].Velocity.y += LocalRandom.frand(2.0f) * RandVel.y;
			Drops[NextDrop].Velocity.z += LocalRandom.frand(2.0f) * RandVel.z;
			Drops[NextDrop].Velocity.Scale(LocalRandom.frand() * 0.1f + 0.9f);
			if (++NextDrop >= NumDrops - 1)
				NextDrop = 0;
		}
	}

	if (Sound) {
		if (!Sound->IsPlaying()) {
			Sound->SetPan(2.0f);
			Sound->Play();
		}
		if (Covered) {
			SoundVolume -= datTimeManager::GetSeconds();
			if (SoundVolume < 0.0f)
				SoundVolume = 0.0f;
		} else {
			SoundVolume += datTimeManager::GetSeconds();
			if (SoundVolume > 1.0f)
				SoundVolume = 1.0f;
		}
		Sound->SetVolume(SoundVolume * 0.15f + 0.1f);
	}

	static float windDir = WindDir;
	static float wantedWindDir = WindDir;
	static float gust;
	if (LocalRandom.irand() % GustRate == 0) {
		Unknown5910 = true;
		Unknown5914 = 0;
		gust = LocalRandom.frand(-1.0f, 1.0f);
		wantedWindDir = gust * GustStrength + WindDir;
	}
	CurrentWindStrength += (WindStrength - CurrentWindStrength) * WindChangeRate;
	windDir += (wantedWindDir - windDir) * WindChangeRate;
	Wind.Set(WindStrength, 0.0f, 0.0f);
	Wind.RotateY(windDir * (PI / 180.0f));

	for (int i = 0; i < NumDrops; i++) {
		Drops[i].Position += Drops[i].Velocity * datTimeManager::GetSeconds();
		if (Drops[i].Position.y < 0.0f)
			Drops[i].Unknown28 = true;
	}
	bool isFlat = true;
	if (road.b.y < 0.9f)
		isFlat = false;
	UpdateSplashes(position, road, offset.Mag(), !hit && found && isFlat, grounds);
}
