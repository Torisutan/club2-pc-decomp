// The file name is in the exe. See occluder.h for the names.
#include "mclevel/occluder.h"

#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/asset.h"
#include "data/tokenizer.h"

mcOccluderSystem *OCCLUDERS;                             // 0x006C2708

const float DEFAULT_ACTIVATE_DISTANCE = 40.0f;           // 0x00649AA0
static float LowestY = -40.0f;                           // 0x00662E70
bool mcOccluderSystem::Enabled = true;                   // 0x00662E75
bool mcOccluderSystem::Unknown6C2938;
bool mcOccluderSystem::Unknown6C2939;
bool mcOccluderSystem::Frozen;                           // 0x006C293A
bool mcOccluderSystem::Unknown6C293B;

// If a sphere in front of the polygon touches it. 0x0051F520
bool SphereTouchesPolygon(const Vector3 &center, float radius, int numVerts, const Vector3 *verts, const Vector4 &plane);

// 0x0051F860
void mcOccluderView::Set(const Vector3 &position, const Vector3 &direction)
{
	Position.Set(position);
	Direction.Set(direction);
}

// 0x0051F890
void mcOccluderSystem::ResetViews()
{
	for (int i = 0; i < MAX_VIEWS; i++)
		Views[i].Unknown30 = false;
}

// 0x0051F8B0
bool mcOccluderPolygon::IsTouched(const Vector3 &center, float radius) const
{
	return SphereTouchesPolygon(center, radius, NumVerts, Verts, Plane);
}

// 0x0051F8D0
void mcOccluderSystem::AddPlane(int index, mcOccluderVolume *volume, const Vector3 &camera, const Vector3 &b, const Vector3 &a)
{
	volume->Planes[index].ComputePlane(camera, a, b);
}

// 0x0051F900
bool mcOccluderSystem::IsHidden(const Vector3 &center, float radius) const
{
	if (!Loaded)
		return false;
	int count = NumVolumes[View];
	if (count == 0)
		return false;
	for (int i = 0; i < count; i++) {
		const mcOccluderVolume &volume = Volumes[View][i];
		const Vector4 &plane = volume.Polygon->Plane;
		if (plane.x * center.x + plane.y * center.y + plane.z * center.z - plane.w > -radius)
			continue;
		bool hidden = true;
		for (int j = 0; j < volume.NumPlanes; j++) {
			if (volume.Planes[j].x * center.x + volume.Planes[j].y * center.y + volume.Planes[j].z * center.z - volume.Planes[j].w > -radius) {
				hidden = false;
				break;
			}
		}
		if (hidden)
			return true;
	}
	return false;
}

// 0x0051F9D0
mcOccluderPolygon::mcOccluderPolygon()
{
#line 1052
	Verts = NEW Vector3[4];
	NumVerts = 4;
}

// 0x0051FA00
mcOccluderPolygon::~mcOccluderPolygon()
{
	if (Verts)
		delete Verts;
	Verts = 0;
}

// 0x0051FA20
void mcOccluderPolygon::SetVert(int index, const Vector3 &vert)
{
	Verts[index].Set(vert);
}

// 0x0051FA50
const Vector3 &mcOccluderPolygon::GetVert(int index) const
{
	return Verts[index];
}

// 0x0051FA60
void mcOccluderPolygon::ComputePlane()
{
	Plane.ComputePlane(Verts[0], Verts[1], Verts[2]);
}

// 0x0051FA80
bool mcOccluderSystem::AllocatePolys(int count)
{
#line 1179
	mcOccluderPolygon *polys = NEW mcOccluderPolygon[count];
	if (!polys)
		return false;
	NumPolys = count;
	Polys = polys;
	return true;
}

// 0x0051FB00
bool mcOccluderSystem::LoadPolys(datBaseTokenizer &tokenizer)
{
	Displayf(" mcOccluderSystem::LoadPolys() ");
	for (int i = 0; i < NumPolys; i++) {
		int numVerts = tokenizer.MatchInt("verts:");
		Polys[i].ActivateDistance = tokenizer.MatchFloat("activate:");
		for (int j = 0; j < numVerts; j++) {
			Vector3 vert;
			vert.x = tokenizer.GetFloat();
			vert.y = tokenizer.GetFloat();
			vert.z = tokenizer.GetFloat();
			Polys[i].SetVert(j, vert);
		}
		Polys[i].ComputePlane();
	}
	Displayf(" mcOccluderSystem::LoadPolys() - %d polys loaded successfully.", NumPolys);
	return true;
}

// 0x0051FBF0
mcOccluderView::mcOccluderView()
{
	Vector3 position(0.0f, 0.0f, 0.0f);
	Vector3 direction(0.0f, 0.0f, 1.0f);
	Set(position, direction);
}

// 0x0051FC40
mcOccluderSystem::mcOccluderSystem()
{
	OCCLUDERS = this;
	NumPolys = 0;
	Polys = 0;
	Unknown0008 = false;
	Loaded = false;
	Unknown000A = false;
	memset(NumVolumes, 0, sizeof(NumVolumes));
	View = 0;
	Unknown0000 = 0;
	Enabled = true;
	Unknown6C2938 = false;
	Unknown6C2939 = false;
	Frozen = false;
	Unknown6C293B = false;
	ResetViews();
}

// 0x0051FF70
void mcOccluderSystem::FreePolys()
{
	delete[] Polys;
	Polys = 0;
	NumPolys = 0;
}

// 0x0051FFC0
bool mcOccluderSystem::LoadHeader(datBaseTokenizer &tokenizer)
{
	FreePolys();
	int version = tokenizer.MatchInt("version:");
	if (version != VERSION) {
		Warningf("*** Invalid occlusion file version %d - expected version %d ***", version, VERSION);
		return false;
	}
	Version = VERSION;
	int numPolys = tokenizer.MatchInt("num_primitives:");
	Displayf(" mcOccluderSystem::LoadHeader() Version %d - %d primitives -", Version, numPolys);
	AllocatePolys(numPolys);
	return true;
}

// 0x00520040
void mcOccluderSystem::Destroy()
{
	FreePolys();
	OCCLUDERS = 0;
	delete this;
}

// 0x00520060
bool mcOccluderSystem::Load(datBaseTokenizer &tokenizer)
{
	if (!LoadHeader(tokenizer))
		return false;
	LoadPolys(tokenizer);
	return true;
}

// 0x00520090
bool mcOccluderSystem::LoadDataset(const char *city, const char *path)
{
	Stream *file = ASSETP->Open(path, city, "occlude", false, true);
	Displayf(" Loading Occluder Dataset for %s ", city);
	if (!file) {
		formatf(Error, sizeof(Error), "mcOccluderSystem::LoadDataset() - could not open file: %s.occ", city);
		return false;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(city, file);
	bool loaded = Load(tokenizer);
	file->Close();
	return loaded;
}

// LINK merged what follows with functions of other files.
// 0x005D8860
void mcOccluderSystem::SetView(int view)
{
	View = view;
}
