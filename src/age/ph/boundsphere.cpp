// The file name is in the style of the others. Names: see boundsphere.h and bound.h.
#include "ph/boundsphere.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/mathinertia.h"
#include "ph/surface.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

// 0x005A0F00
phBoundSphere::~phBoundSphere()
{
}

// 0x005A0F10
float phBoundSphere::GetVolume() const
{
	return Radius * Radius * Radius * (4.0f / 3.0f * 3.14159265f);
}

// 0x005A0F30
phMaterial *phBoundSphere::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005A0F40
void phBoundSphere::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005A0F50
phMaterial *phBoundSphere::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005A0FD0
void phBoundSphere::SetRadius(float radius)
{
	Radius = radius;
	CalculateExtents();
}

// 0x005A0FF0
void phBoundSphere::ShiftOffset(const Vector3 &offset)
{
	Vector3 sum;
	sum.Add(Offset, offset);
	phBound::SetOffset(sum);
	CalculateExtents();
}

// 0x005A1040
void phBoundSphere::CalculateExtents()
{
	Max.Set(Radius);
	Min.Set(-Radius);
	Unknown3C = Radius;
	if (IsOffset) {
		Max.Add(Offset);
		Min.Add(Offset);
		Unknown3C += Offset.Mag();
	}
	UpdateTolerance();
}

// 0x005A10D0
Vector3 phBoundSphere::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeSphereAngInertia(mass, Radius, angInertia);
	return angInertia;
}

// 0x005A1110
bool phBoundSphere::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetRadius(radius);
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
		if (tokenizer.GetInt() > 0)
			Material = lvlMaterialMgr::GetInstance()->Load(tokenizer);
	}
	return true;
}

// 0x005A11E0
bool phBoundSphere::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.MatchToken("radius:");
	float radius = tokenizer.GetFloat();
	SetRadius(radius);
	Vector3 v;
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	return true;
}

// 0x005A1280
bool phBoundSphere::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radius: ");
	tokenizer.Put(Radius);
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
	Material->Save(tokenizer);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A1390
bool phBoundSphere::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Radius);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A1A80
bool phBoundSphere::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	float radius2 = Radius * Radius;
	Vector3 start(segment->StartPos);
	if (IsOffset)
		start.Subtract(Offset);
	if (start.Mag2() < radius2)
		return false;
	Vector3 direction(segment->EndPos);
	direction.Subtract(segment->StartPos);
	float t1, t2;
	if (!SegmentToSphereIntersections(start, direction, radius2, &t1, &t2) || t1 > maxDistance)
		return false;
	if (!intersection)
		return true;
	if (segment->Flag == 2)
		return true;
	direction.Scale(t1);
	Vector3 position(segment->StartPos);
	position.Add(direction);
	Vector3 normal;
	normal.Add(direction, start);
	normal.Normalize();
	intersection->Set(position, normal, t1, 0.0f, 0, true, 0);
	return true;
}

// 0x005A21D0
phBoundSphere::phBoundSphere(float radius)
{
	Type = SPHERE;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Radius = radius;
	Offset.Zero();
	CalculateExtents();
}
