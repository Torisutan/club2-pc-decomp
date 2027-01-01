// The file name is in the style of the others. A hotdog is a cylinder along y with half a sphere at each end.
#include "ph/bound.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"
#include "data/tokenizer.h"
#include "data/resource.h"
#include "vector/mathutil.h"

// Our name.
inline float Square(float x)
{
	return x * x;
}

// 0x005CA8D0
void phBoundHotdog::SetSize(float radius, float length)
{
	HotdogRadius = radius;
	Length = length;
	Radius = length * 0.5f + radius;
	Offset.Zero();
	CalculateExtents();
}

// 0x005CA910
phBoundHotdog::~phBoundHotdog()
{
}

// 0x005CA920
float phBoundHotdog::GetVolume() const
{
	return Square(HotdogRadius) * (HotdogRadius * (4.0f / 3.0f) + Length) * 3.14159265f;
}

// 0x005CA940
phMaterial *phBoundHotdog::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005CA950
void phBoundHotdog::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005CA960
phMaterial *phBoundHotdog::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005CA980
phBoundHotdog::phBoundHotdog(datResource &resource) : phBound(resource)
{
	Material = (phMaterial *)resource.Translate((int)Material, MAKE_MAGIC('P', 'M', 'T', '0'));
}

// 0x005CA9F0
void phBoundHotdog::CalculateExtents()
{
	Radius = Length * 0.5f + HotdogRadius;
	Max.Set(HotdogRadius, Radius, HotdogRadius);
	Min.Negate(Max);
	Unknown3C = Radius;
	if (IsOffset) {
		Max.Add(Offset);
		Min.Add(Offset);
		Vector3 end(Offset.x, fabsf(Offset.y) + Length * 0.5f, Offset.z);
		Unknown3C = end.Mag() + HotdogRadius;
	}
	UpdateTolerance();
}

// 0x005CAAB0
void phBoundHotdog::SetOffset(const Vector3 &offset)
{
	phBound::SetOffset(offset);
	CalculateExtents();
}

// 0x005CAAD0
void phBoundHotdog::ShiftOffset(const Vector3 &offset)
{
	Vector3 sum;
	sum.Add(Offset, offset);
	SetOffset(sum);
}

// 0x005CAB10
Vector3 phBoundHotdog::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeHotdogAngInertia(mass, HotdogRadius, Length, angInertia);
	return angInertia;
}

// 0x005CAB50
float phBoundHotdog::GetExtent(const Vector3 &direction) const
{
	Vector3 unit(direction);
	unit.Normalize();
	return unit.DotProduct(Offset) + fabsf(direction.y) * Length * 0.5f + HotdogRadius;
}

// 0x005CAD60
bool phBoundHotdog::IsInside(const Vector3 &point) const
{
	float end = Length * 0.5f + HotdogRadius;
	if (point.y > end)
		return false;
	if (point.y < -end)
		return false;
	float radius = HotdogRadius;
	float distance2 = point.x * point.x + point.z * point.z;
	if (distance2 > Square(radius))
		return false;
	float half = Length * 0.5f;
	if (point.y > half) {
		float y = point.y - half;
		if (y * y + distance2 > Square(HotdogRadius))
			return false;
	}
	if (point.y < -half) {
		float y = point.y + half;
		if (y * y + distance2 > Square(HotdogRadius))
			return false;
	}
	return true;
}

// 0x005CB390
Vector3 phBoundHotdog::ComputeNormal(const Vector3 &position, int part) const
{
	Vector3 normal;
	if (part == 2) {
		normal.Set(position.x, 0.0f, position.z);
	} else if (part == 1) {
		normal.Set(position);
		normal.y -= Length * 0.5f;
	} else {
		normal.Set(position);
		normal.y += Length * 0.5f;
	}
	normal.Normalize();
	return normal;
}

// 0x005CC3E0
bool phBoundHotdog::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("length:");
	float length = tokenizer.GetFloat();
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetSize(radius, length);
	Vector3 v;
	if (tokenizer.CheckToken("centroid:")) {
		tokenizer.GetVector(v);
		SetOffset(v);
	}
	if (tokenizer.CheckToken("cg:")) {
		tokenizer.GetVector(v);
		SetCentroid(v);
	} else if (IsOffset) {
		SetCentroid(Offset);
	}
	if (tokenizer.CheckToken("materials:")) {
		if (tokenizer.GetInt() == 1)
			Material = phMaterialMgr::GetInstance()->Load(tokenizer);
	}
	return true;
}

// 0x005CC4E0
bool phBoundHotdog::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	float length = tokenizer.GetFloat();
	float radius = tokenizer.GetFloat();
	SetSize(radius, length);
	Vector3 v;
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	return true;
}

// 0x005CC580
bool phBoundHotdog::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("length: ");
	tokenizer.Put(Length);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radius: ");
	tokenizer.Put(HotdogRadius);
	tokenizer.PutDelimiter("\n");
	if (IsOffset) {
		tokenizer.PutDelimiter("centroid: ");
		tokenizer.Put(Offset);
		tokenizer.PutDelimiter("\n");
	}
	if (HasCentroid) {
		tokenizer.PutDelimiter("cg: ");
		tokenizer.Put(Centroid);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("materials: ");
	tokenizer.Put(NumMaterials);
	tokenizer.PutDelimiter("\n");
	if (NumMaterials == 1) {
		Material->Save(tokenizer);
		tokenizer.PutDelimiter("\n");
	}
	return true;
}

// 0x005CC6C0
bool phBoundHotdog::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Length);
	tokenizer.Put(HotdogRadius);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	return true;
}

// 0x005CC730
phBoundHotdog::phBoundHotdog()
{
	Type = HOTDOG;
	HotdogRadius = 1.0f;
	Length = 1.0f;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Offset.Zero();
	CalculateExtents();
}
