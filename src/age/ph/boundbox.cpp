// The file name is in the style of the others. Names: see boundbox.h and bound.h.
#include "ph/boundbox.h"
#include "data/resource.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "ph/materialmgr.h"
#include "ph/mathinertia.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"
#include <float.h>
#include <string.h>

#define INV_SQRT2 0.70710678f

Vector3 phBoundBox::UnitVertices[8] = {
	Vector3(0.5f, 0.5f, 0.5f), Vector3(-0.5f, 0.5f, 0.5f), Vector3(-0.5f, -0.5f, 0.5f), Vector3(0.5f, -0.5f, 0.5f),
	Vector3(0.5f, 0.5f, -0.5f), Vector3(-0.5f, 0.5f, -0.5f), Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, -0.5f, -0.5f)
};

Vector3 phBoundBox::FaceNormals[6] = {                   // 0x00674208
	Vector3(1.0f, 0.0f, 0.0f), Vector3(-1.0f, 0.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f),
	Vector3(0.0f, -1.0f, 0.0f), Vector3(0.0f, 0.0f, 1.0f), Vector3(0.0f, 0.0f, -1.0f)
};

Vector3 phBoundBox::EdgeNormals[12] = {                  // 0x00674250
	Vector3(0.0f, INV_SQRT2, INV_SQRT2), Vector3(-INV_SQRT2, 0.0f, INV_SQRT2), Vector3(0.0f, -INV_SQRT2, INV_SQRT2),
	Vector3(INV_SQRT2, 0.0f, INV_SQRT2), Vector3(0.0f, INV_SQRT2, -INV_SQRT2), Vector3(-INV_SQRT2, 0.0f, -INV_SQRT2),
	Vector3(0.0f, -INV_SQRT2, -INV_SQRT2), Vector3(INV_SQRT2, 0.0f, -INV_SQRT2), Vector3(INV_SQRT2, INV_SQRT2, 0.0f),
	Vector3(-INV_SQRT2, INV_SQRT2, 0.0f), Vector3(-INV_SQRT2, -INV_SQRT2, 0.0f), Vector3(INV_SQRT2, -INV_SQRT2, 0.0f)
};

Vector3 phBoundBox::VertexNormals[8] = {                 // 0x006742E0
	Vector3(1.0f, 1.0f, 1.0f), Vector3(-1.0f, 1.0f, 1.0f), Vector3(-1.0f, -1.0f, 1.0f), Vector3(1.0f, -1.0f, 1.0f),
	Vector3(1.0f, 1.0f, -1.0f), Vector3(-1.0f, 1.0f, -1.0f), Vector3(-1.0f, -1.0f, -1.0f), Vector3(1.0f, -1.0f, -1.0f)
};

phPolyPair phBoundBox::EdgeVertices[12] = {              // 0x00674340
	phPolyPair(0, 1), phPolyPair(1, 2), phPolyPair(2, 3), phPolyPair(3, 0), phPolyPair(4, 5), phPolyPair(5, 6),
	phPolyPair(6, 7), phPolyPair(7, 4), phPolyPair(0, 4), phPolyPair(1, 5), phPolyPair(2, 6), phPolyPair(3, 7)
};

// The tables and variables of the impacts between two boxes. All their names are ours.
static const unsigned short FaceEdges[6][4] = {
	{ 8, 3, 11, 7 }, { 1, 9, 5, 10 }, { 0, 8, 4, 9 }, { 11, 2, 10, 6 }, { 3, 0, 1, 2 }, { 4, 7, 6, 5 }
};
static const unsigned short VertexEdges[8][3] = {
	{ 0, 3, 8 }, { 0, 9, 1 }, { 2, 1, 10 }, { 3, 2, 11 }, { 4, 8, 7 }, { 4, 5, 9 }, { 5, 6, 10 }, { 6, 7, 11 }
};
static const unsigned short EdgeFaces[12][2] = {
	{ 2, 4 }, { 1, 4 }, { 3, 4 }, { 0, 4 }, { 2, 5 }, { 1, 5 }, { 3, 5 }, { 0, 5 }, { 0, 2 }, { 1, 2 }, { 1, 3 }, { 0, 3 }
};

// Moves a point with a body, from its last matrix to its new one. In another file, the names of the parameters are ours.
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);

static int NumBoxImpacts;                // -1 if the boxes are apart
static float BestTime;
static float MaxTime;
static float BestDepth;

// The edge between two faces, -1 if there is none.
// 0x005A8010
int FindEdge(int face1, int face2)
{
	for (int i = 0; i < 12; i++) {
		int a = EdgeFaces[i][0];
		int b = EdgeFaces[i][1];
		if ((a == face1 && b == face2) || (a == face2 && b == face1))
			return i;
	}
	return -1;
}

// 0x005A8A00
phBoundBox::~phBoundBox()
{
}

// 0x005A8A10
phMaterial *phBoundBox::GetMaterialByIndex(int index) const
{
	return Material;
}

// 0x005A8A20
void phBoundBox::SetMaterial(phMaterial *material)
{
	Material = material;
}

// 0x005A8A30
phMaterial *phBoundBox::GetMaterial(int index, int part) const
{
	return Material;
}

// 0x005A8A40
float phBoundBox::GetVolume() const
{
	return (Max.x - Min.x) * (Max.y - Min.y) * (Max.z - Min.z);
}

// 0x005A8A60
float phBoundBox::GetEdgeCosine(int edge) const
{
	return 0.70710678f;
}

// 0x005A8A70
bool phBoundBox::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("size: ");
	tokenizer.Put(Size);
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
	if (NumMaterials > 0)
		Material->Save(tokenizer);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A8B90
bool phBoundBox::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.Put(Size);
	tokenizer.Put(Offset);
	tokenizer.Put(Centroid);
	tokenizer.Put(NumMaterials);
	if (NumMaterials)
		Material->SaveBinary(tokenizer.GetStream());
	return true;
}

// 0x005A8C00
void phBoundBox::SetSize(const Vector3 &size)
{
	Size.Set(size);
	for (int i = 7; i >= 0; i--) {
		Vector3 *vertex = &BoxVertices[i];
		vertex->Multiply(UnitVertices[i], size);
		BoxVertices[i].Add(Offset);
	}
	for (int j = 5; j >= 0; j--)
		BoxPolygons[j].CalculateNormal(BoxVertices);
	CalculateExtents();
}

// 0x005A8CB0
void phBoundBox::SetOffset(const Vector3 &offset)
{
	Vector3 *vertices = Vertices;
	for (int i = 7; i >= 0; i--) {
		vertices[i].Set(UnitVertices[i].x * Size.x, UnitVertices[i].y * Size.y, UnitVertices[i].z * Size.z);
		vertices[i].Add(offset);
	}
	phBound::SetOffset(offset);
	CalculateExtents();
}

// 0x005A8D40
void phBoundBox::ShiftOffset(const Vector3 &offset)
{
	for (int i = 0; i < 8; i++)
		BoxVertices[i].Add(offset);
	CalculateExtents();
}

// 0x005A8EB0
void phBoundBox::CalculateExtents()
{
	Max.Scale(Size, 0.5f);
	Min.Negate(Max);
	Radius = Max.Length();
	Max.Add(Offset);
	Min.Add(Offset);
	Unknown3C = sqrtf(::Max(Max.Length2(), Min.Length2()));
	UpdateTolerance();
}

// 0x005A8FB0
float phBoundBox::GetExtent(const Vector3 &direction) const
{
	Vector3 v(direction);
	v.Normalize();
	Vector3 halfSize(Max);
	halfSize.Subtract(Min);
	halfSize.Scale(0.5f);
	return v.Dot(Offset) + fabsf(v.x * halfSize.x) + fabsf(v.y * halfSize.y) + fabsf(v.z * halfSize.z);
}

// 0x005A9060
const Vector3 &phBoundBox::GetEdgeNormal(int edge, Vector3 &normal) const
{
	return EdgeNormals[edge];
}

// 0x005A9080
Vector3 phBoundBox::ComputeAngInertia(float mass) const
{
	Vector3 angInertia;
	ComputeBoxAngInertia(mass, Max.x - Min.x, Max.y - Min.y, Max.z - Min.z, angInertia);
	return angInertia;
}

static int AxisUsed[3][3];
static int AxisSign[3][3];
static float AxisCosine[3][3];
static Vector3 OtherAxes[3];             // the axes of one box in the space of the other
static Vector3 OtherVertices[8];
static unsigned char EdgePairs[12][12];  // for an edge of each box, what has already been tested with them

// A vertex of one box touches a face of the other: its edges need no test with those of the face.
// 0x005A94D0
void MarkVertexFace(int vertex, int face, bool isFirst)
{
	int i;
	if (isFirst) {
		for (i = 0; i < 3; i++) {
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][0]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][1]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][2]] |= 1;
			EdgePairs[VertexEdges[vertex][i]][FaceEdges[face][3]] |= 1;
		}
	} else {
		for (i = 0; i < 3; i++) {
			int edge = VertexEdges[vertex][i];
			EdgePairs[FaceEdges[face][0]][edge] |= 2;
			EdgePairs[FaceEdges[face][1]][edge] |= 2;
			EdgePairs[FaceEdges[face][2]][edge] |= 2;
			EdgePairs[FaceEdges[face][3]][edge] |= 2;
		}
	}
}

// 0x005A95E0
void MarkEdgeFace(int edge, int face, bool isFirst)
{
	if (isFirst) {
		EdgePairs[edge][FaceEdges[face][0]] |= 4;
		EdgePairs[edge][FaceEdges[face][1]] |= 4;
		EdgePairs[edge][FaceEdges[face][2]] |= 4;
		EdgePairs[edge][FaceEdges[face][3]] |= 4;
	} else {
		EdgePairs[FaceEdges[face][0]][edge] |= 4;
		EdgePairs[FaceEdges[face][1]][edge] |= 4;
		EdgePairs[FaceEdges[face][2]][edge] |= 4;
		EdgePairs[FaceEdges[face][3]][edge] |= 4;
	}
}

// 0x005A96E0
void MarkEdgeFace(int edge, int face)
{
	EdgePairs[edge][FaceEdges[face][0]] |= 4;
	EdgePairs[edge][FaceEdges[face][1]] |= 4;
	EdgePairs[edge][FaceEdges[face][2]] |= 4;
	EdgePairs[edge][FaceEdges[face][3]] |= 4;
}

// Sets the axes and the vertices of one box in the space of the other. The offset is that of its center.
// 0x005A9760
void SetOtherBox(const Vector3 &halfSize, const Vector3 &offset, bool isA)
{
	if (isA) {
		OtherAxes[0].Set(AxisCosine[0][0], AxisCosine[0][1], AxisCosine[0][2]);
		OtherAxes[1].Set(AxisCosine[1][0], AxisCosine[1][1], AxisCosine[1][2]);
		OtherAxes[2].Set(AxisCosine[2][0], AxisCosine[2][1], AxisCosine[2][2]);
	} else {
		OtherAxes[0].Set(AxisCosine[0][0], AxisCosine[1][0], AxisCosine[2][0]);
		OtherAxes[1].Set(AxisCosine[0][1], AxisCosine[1][1], AxisCosine[2][1]);
		OtherAxes[2].Set(AxisCosine[0][2], AxisCosine[1][2], AxisCosine[2][2]);
	}
	Vector3 x, y, z;
	x.Scale(OtherAxes[0], halfSize.x);
	y.Scale(OtherAxes[1], halfSize.y);
	z.Scale(OtherAxes[2], halfSize.z);
	OtherVertices[0].Add(y, x);
	OtherVertices[1].Subtract(y, x);
	OtherVertices[2].Negate(OtherVertices[0]);
	OtherVertices[3].Negate(OtherVertices[1]);
	OtherVertices[0].Add(z);
	OtherVertices[1].Add(z);
	OtherVertices[2].Add(z);
	OtherVertices[3].Add(z);
	OtherVertices[4].Negate(OtherVertices[2]);
	OtherVertices[5].Negate(OtherVertices[3]);
	OtherVertices[6].Negate(OtherVertices[0]);
	OtherVertices[7].Negate(OtherVertices[1]);
	OtherVertices[0].Add(offset);
	OtherVertices[1].Add(offset);
	OtherVertices[2].Add(offset);
	OtherVertices[3].Add(offset);
	OtherVertices[4].Add(offset);
	OtherVertices[5].Add(offset);
	OtherVertices[6].Add(offset);
	OtherVertices[7].Add(offset);
}

// The sign of the cosine of two axes, and 0 for the first one if they are almost at a right angle.
// 0x005A9BF0
void GetAxisSign(float cosine, int *sign, int *exactSign)
{
	if (cosine > 0.035f) {
		*sign = 1;
		*exactSign = 1;
	} else if (cosine > 0.0f) {
		*sign = 0;
		*exactSign = 1;
	} else if (cosine < -0.035f) {
		*sign = -1;
		*exactSign = -1;
	} else if (cosine < 0.0f) {
		*sign = 0;
		*exactSign = -1;
	} else {
		*sign = 0;
		*exactSign = 0;
	}
}

// Uses the pair of axes with the largest cosine of those that are left.
// 0x005A9CA0
void UseBestAxis()
{
	int bestRow = -1;
	int bestColumn = -1;
	float best = 0.0f;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			if (AxisUsed[i][j] == 0 && AxisSign[i][j] != 0) {
				float cosine = fabsf(AxisCosine[i][j]);
				if (cosine > best) {
					best = cosine;
					bestRow = i;
					bestColumn = j;
				}
			}
		}
	}
	AxisUsed[bestRow][bestColumn] = AxisSign[bestRow][bestColumn];
}

// Whether each axis of both boxes has one or two axes left.
// 0x005A9D20
bool HasFreeAxes()
{
	for (int i = 0; i < 3; i++) {
		int row = 0;
		int column = 0;
		if (AxisUsed[i][0] == 0)
			row++;
		if (AxisUsed[0][i] == 0)
			column++;
		if (AxisUsed[i][1] == 0)
			row++;
		if (AxisUsed[1][i] == 0)
			column++;
		if (AxisUsed[i][2] == 0)
			row++;
		if (AxisUsed[2][i] == 0)
			column++;
		if ((row != 1 && row != 2) || (column != 1 && column != 2))
			return false;
	}
	return true;
}

// As UseBestAxis, but only with a pair that keeps axes free.
// 0x005A9DA0
void UseBestFreeAxis()
{
	int bestRow = -1;
	int bestColumn = -1;
	float best = 0.0f;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			if (AxisUsed[i][j] == 0 && AxisSign[i][j] != 0) {
				float cosine = fabsf(AxisCosine[i][j]);
				if (cosine > best) {
					AxisUsed[i][j] = 1;
					if (HasFreeAxes()) {
						best = cosine;
						bestRow = i;
						bestColumn = j;
					}
					AxisUsed[i][j] = 0;
				}
			}
		}
	}
	AxisUsed[bestRow][bestColumn] = AxisSign[bestRow][bestColumn];
}

static const unsigned short QuadVertices[6][4] = {
	{ 4, 0, 3, 7 }, { 2, 1, 5, 6 }, { 1, 0, 4, 5 }, { 7, 3, 2, 6 }, { 3, 0, 1, 2 }, { 5, 4, 7, 6 }
};

// Whether an impact is better than the one that has been found. The point moves with both boxes: its way along the normal and the
// depth give the time since the impact.
// 0x005A9E50
bool IsBetterImpact(const Vector3 &point, const Vector3 &normal, float depth, const Matrix34 &lastA, const Matrix34 &a, const Matrix34 &lastB,
	const Matrix34 &b, float tolerance)
{
	Vector3 pointA, pointB, way;
	FUN_005bdd50(lastA, a, point, pointA);
	FUN_005bdd50(lastB, b, point, pointB);
	way.Subtract(pointB, pointA);
	float distance = DotProduct(way.x, way.y, way.z, normal.x, normal.y, normal.z);
	float penetration = depth - tolerance;
	float time, newDepth;
	if (distance > 0.0f) {
		if (penetration > 0.0f) {
			time = penetration / distance;
			newDepth = penetration;
		} else {
			time = 0.0f;
			newDepth = 0.0f;
		}
	} else {
		time = FLT_MAX;
		newDepth = penetration;
	}
	if (NumBoxImpacts > 0 && ((BestTime < MaxTime && BestTime <= time) || BestDepth <= newDepth))
		return false;
	BestTime = time;
	BestDepth = newDepth;
	return true;
}

// 0x005ABAD0
int phBoundBox::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	const Vector3 &start = segment->StartPos;
	const Vector3 &end = segment->EndPos;
	Vector3 dir, normal1, normal2;
	float t1, t2;
	int side1, side2;
	dir.Subtract(end, start);
	int count = FUN_006112b0(start, dir, Min, Max, &t1, &t2, &normal1, &normal2, &side1, &side2);
	if ((!in || segment->Flag == 3) && count > 0)
		return 1;
	if (count >= 1) {
		Vector3 v;
		v.Subtract(end, BoxVertices[QuadVertices[side1][0]]);
		in->Depth = -v.Dot(normal1);
		in->Normal.Set(normal1);
		in->Position.AddScaled(start, dir, t1);
		in->Index = side1;
		in->IsFront = true;
		in->Distance = t1;
	}
	if (count == 2) {
		if (out) {
			Vector3 v;
			v.Subtract(start, BoxVertices[QuadVertices[side2][0]]);
			out->Depth = -v.Dot(normal2);
			out->Normal.Set(normal2);
			out->Position.AddScaled(start, dir, t2);
			out->Index = side2;
			out->IsFront = false;
			out->Distance = t2;
		} else {
			count = 1;
		}
	}
	return count;
}

// 0x005ABCB0
bool phBoundBox::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 local(point);
	if (IsOffset)
		local.Subtract(Offset);
	Vector3 halfSize;
	halfSize.Subtract(Max, Min);
	halfSize.Scale(0.5f);
	for (int i = 0; i < 3; i++) {
		if (local[i] > halfSize[i] || local[i] < -halfSize[i])
			return false;
	}
	Vector3 depth;
	depth.Abs(local);
	depth.Negate();
	depth.Add(halfSize);
	int axis = FUN_0060fbc0(depth.x, depth.y, depth.z);
	int side = axis * 2;
	if (local[axis] < 0.0f)
		side++;
	intersection->Set(point, FaceNormals[side], 0.0f, depth[axis], side, false, 0);
	return true;
}

// 0x005AD5A0
bool phBoundBox::TestSegmentSlave(const phSegment *segment, phIntersection *intersection, int *side, float maxDistance) const
{
	const Vector3 &start = segment->StartPos;
	const Vector3 &end = segment->EndPos;
	Vector3 dir, normal1, normal2;
	float t1, t2;
	int side1, side2;
	dir.Set(end.x - start.x, end.y - start.y, end.z - start.z);
	if (!FUN_006112b0(start, dir, Min, Max, &t1, &t2, &normal1, &normal2, &side1, &side2))
		return false;
	if (t1 > maxDistance)
		return false;
	if (intersection && side) {
		Vector3 v;
		v.Subtract(end, BoxVertices[QuadVertices[side1][0]]);
		intersection->Depth = -v.Dot(FaceNormals[side1]);
		intersection->Normal.Set(FaceNormals[side1]);
		intersection->Position.Lerp(t1, start, end);
		intersection->IsFront = true;
		intersection->Distance = t1;
		*side = side1;
	}
	return true;
}

// 0x005AD6E0
phBoundBox::phBoundBox()
{
	Type = BOX;
	Edges = EdgeVertices;
	NumEdges = 12;
	NumPolygons = 6;
	NumVertices = 8;
	Vertices = BoxVertices;
	Polygons = BoxPolygons;
	NumMaterials = 1;
	phMaterialMgr::GetInstance();
	Material = phMaterialMgr::Default;
	Size.Set(1.0f);
	memcpy(BoxVertices, UnitVertices, sizeof(BoxVertices));
	for (int i = 0; i < 6; i++) {
		BoxPolygons[i].InitQuad(QuadVertices[i][0], QuadVertices[i][1], QuadVertices[i][2], QuadVertices[i][3], BoxVertices);
		for (int j = 0; j < 4; j++)
			BoxPolygons[i].Edges[j] = FaceEdges[i][j];
		BoxPolygons[i].Material = 0;
	}
	Offset.Zero();
	CalculateExtents();
}

// 0x005AD850
phBoundBox::phBoundBox(datResource &resource) : phBoundPolygonal(resource)
{
	Material = (phMaterial *)resource.Translate((int)Material, MAKE_MAGIC('P', 'M', 'T', '0'));
	Edges = EdgeVertices;
	CalculateExtents();
}

// 0x005AD8E0
bool phBoundBox::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	Vector3 v;
	tokenizer.MatchToken("size:");
	tokenizer.GetVector(v);
	SetSize(v);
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
	CalculateExtents();
	return true;
}

// 0x005AD9D0
bool phBoundBox::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	Vector3 v;
	tokenizer.GetVector(v);
	SetSize(v);
	tokenizer.GetVector(v);
	SetOffset(v);
	tokenizer.GetVector(v);
	SetCentroid(v);
	if (tokenizer.GetInt() == 1)
		Material = phMaterialMgr::GetInstance()->Load(tokenizer.GetStream());
	CalculateExtents();
	return true;
}

// 0x005AEB30
bool phBoundBox::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	phIntersection temp;
	if (!intersection || segment->Flag == 2) {
		if (TestSegmentSlave(segment, &temp, &temp.Index, maxDistance))
			return true;
	} else {
		if (TestSegmentSlave(segment, intersection, &intersection->Index, maxDistance))
			return true;
	}
	return false;
}
