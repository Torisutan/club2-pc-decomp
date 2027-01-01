#include "vector/vector2.h"
// Not exact yet, from src/age/ph/boundbox.cpp.
#include "ph/boundbox.h"

// The x of both additions of Offset has its operands in the other order (10 variants).
// 0x005A8EB0
void phBoundBox::CalculateExtents()
{
	Max.Scale(Size, 0.5f);
	Min.Negate(Max);
	Radius = Max.Mag();
	Max.Add(Offset);
	Min.Add(Offset);
	Unknown3C = sqrtf(::Max(Max.Mag2(), Min.Mag2()));
	UpdateTolerance();
}

// As phBoundSphere(datResource &): one register in the reference, and the order of two instructions (6 variants). With a cast
// in place of PlaceReference only the register differs.
// 0x005AD850
phBoundBox::phBoundBox(datResource &resource) : phBoundPolygonal(resource)
{
	resource.PlaceReference(Material, MAKE_MAGIC('P', 'M', 'T', '0'));
	Edges = EdgeVertices;
	CalculateExtents();
}

// Same code, but retail keeps the distance in a slot of its own and we reuse the slot of the first argument (7 variants).
// The face with the smallest distance to the point.
// 0x005A83A0
int FindNearestFace(const Vector3 &halfSize, const Vector3 &point)
{
	float best = FLT_MAX;
	int face = -1;
	float distance = halfSize.x - point.x;
	if (distance < best) {
		best = distance;
		face = 0;
	}
	distance = halfSize.x + point.x;
	if (distance < best) {
		best = distance;
		face = 1;
	}
	distance = halfSize.y - point.y;
	if (distance < best) {
		best = distance;
		face = 2;
	}
	distance = halfSize.y + point.y;
	if (distance < best) {
		best = distance;
		face = 3;
	}
	distance = halfSize.z - point.z;
	if (distance < best) {
		best = distance;
		face = 4;
	}
	distance = halfSize.z + point.z;
	if (distance < best) {
		best = distance;
		face = 5;
	}
	return face;
}

// Where a coordinate is: 0 below the box, 1 beside it, 2 above.
inline int GetRegion(const float &position, const float &halfSize)
{
	return -halfSize < position ? (position >= halfSize ? 2 : 1) : 0;
}

// 10 variants. Retail keeps the region of x in eax first and moves it to esi, and adds up the last sum as (z + region) + z * 8; we
// keep it in esi from the start. The 27 cases are the same.
// What part of the box is the nearest one to a point outside of it: a vertex (0), an edge (1) or a face (2), and which one.
// -1 if the point is inside.
// 0x005A8050
void FindNearestPart(const Vector3 &halfSize, const Vector3 &point, int *type, int *index)
{
	int region = GetRegion(point.x, halfSize.x);
	region += GetRegion(point.y, halfSize.y) * 3;
	region += GetRegion(point.z, halfSize.z) * 9;
	switch (region) {
	case 0:
		*type = 0;
		*index = 6;
		break;
	case 1:
		*type = 1;
		*index = 6;
		break;
	case 2:
		*type = 0;
		*index = 7;
		break;
	case 3:
		*type = 1;
		*index = 5;
		break;
	case 4:
		*type = 2;
		*index = 5;
		break;
	case 5:
		*type = 1;
		*index = 7;
		break;
	case 6:
		*type = 0;
		*index = 5;
		break;
	case 7:
		*type = 1;
		*index = 4;
		break;
	case 8:
		*type = 0;
		*index = 4;
		break;
	case 9:
		*type = 1;
		*index = 10;
		break;
	case 10:
		*type = 2;
		*index = 3;
		break;
	case 11:
		*type = 1;
		*index = 11;
		break;
	case 12:
		*type = 2;
		*index = 1;
		break;
	case 13:
		*type = -1;
		*index = -1;
		break;
	case 14:
		*type = 2;
		*index = 0;
		break;
	case 15:
		*type = 1;
		*index = 9;
		break;
	case 16:
		*type = 2;
		*index = 2;
		break;
	case 17:
		*type = 1;
		*index = 8;
		break;
	case 18:
		*type = 0;
		*index = 2;
		break;
	case 19:
		*type = 1;
		*index = 2;
		break;
	case 20:
		*type = 0;
		*index = 3;
		break;
	case 21:
		*type = 1;
		*index = 1;
		break;
	case 22:
		*type = 2;
		*index = 4;
		break;
	case 23:
		*type = 1;
		*index = 3;
		break;
	case 24:
		*type = 0;
		*index = 1;
		break;
	case 25:
		*type = 1;
		*index = 0;
		break;
	case 26:
		*type = 0;
		*index = 0;
		break;
	}
}

// Moves a point with a body, from its last matrix to its new one. In another file, the names of the parameters are ours.
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved);

static int NumBoxImpacts;                // -1 if the boxes are apart
static float BestTime;
static float MaxTime;
static float BestDepth;

// 10 variants. Differs only in the order of two terms of the dot product: written in place as x * x + z * z + y * y it is exact,
// through Dot not (as phBoundForceField::TestSegment).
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
	float distance = way.Dot(normal);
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

// 10 variants. Differs only in the order of the first two terms of the x row of the last Transform3x3 (normal).
// 0x005A90D0
bool phBoundBox::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 worldMovement, movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, worldMovement);
	matrixA.UnTransform3x3(worldMovement, movement);
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	matrixA.UnTransform3x3(center, end);
	Vector3 start;
	start.Subtract(end, movement);
	float radius = boundB->GetRadius();
	float depth = 0.0f;
	float length = movement.Mag();
	Vector3 position, normal, positionB;
	bool isHit = false;
	if (TestHotdog(start, movement, radius, length, position, normal, depth, true)) {
		isHit = true;
		float t = depth / length;
		positionB.AddScaled(position, movement, t);
		depth = -(normal.Dot(movement) * t);
	} else if (TestSphere(end, radius, position, normal, depth)) {
		isHit = true;
		positionB.SubtractScaled(position, normal, depth);
	}
	if (isHit) {
		center.Set(position);
		Vector3 halfSize(Max);
		if (IsOffset) {
			halfSize.Subtract(Offset);
			center.Subtract(Offset);
		}
		int type, index;
		FindNearestPart(halfSize, center, &type, &index);
		normal.Negate();
		matrixA.Transform(position);
		matrixA.Transform(positionB);
		matrixA.Transform3x3(normal);
		impact->AddContact(position, positionB, normal, depth, type, index, 0);
	}
	return isHit;
}

// 10 variants. Differs in case 2 (retail keeps index in esi and &halfSize[axis1] on the stack, and calculates depth between the last two copies of position), in the order of two loads in case -1, and in 4 bytes of stack.
// 0x005ABE10
bool phBoundBox::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	Vector3 halfSize(Max);
	Vector3 local(center);
	if (IsOffset) {
		halfSize.Subtract(Offset);
		local.Subtract(Offset);
	}
	Vector3 reach;
	reach.Set(halfSize);
	reach.AddScalar(radius);
	if (local.x > reach.x || -reach.x > local.x || local.y > reach.y || -reach.y > local.y || local.z > reach.z || -reach.z > local.z)
		return false;
	int type, index;
	FindNearestPart(halfSize, local, &type, &index);
	switch (type) {
	case 0: {
		Vector3 vertex(UnitVertices[index]);
		vertex.Scale(2.0f);
		vertex.Multiply(halfSize);
		normal.Subtract(local, vertex);
		float distance2 = normal.Mag2();
		depth = distance2;
		if (radius * radius < distance2)
			return false;
		if (distance2 > 0.0f) {
			depth = distance2 = sqrtf(distance2);
			normal.InvScale(distance2);
		} else {
			depth = 0.0f;
			normal.Normalize(VertexNormals[index]);
		}
		position.Set(vertex);
		depth = radius - depth;
		break;
	}
	case 1: {
		int face1 = EdgeFaces[index][0];
		int face2 = EdgeFaces[index][1];
		int axis1 = face1 / 2;
		int axis2 = face2 / 2;
		int axis3 = 3 - axis2 - axis1;
		normal[axis1] = local[axis1] - halfSize[axis1] * FaceNormals[face1][axis1];
		normal[axis2] = local[axis2] - halfSize[axis2] * FaceNormals[face2][axis2];
		float distance2 = normal[axis1] * normal[axis1] + normal[axis2] * normal[axis2];
		depth = distance2;
		if (radius * radius < distance2)
			return false;
		if (distance2 > 0.0f) {
			depth = sqrtf(distance2);
			float scale = 1.0f / depth;
			normal[axis1] *= scale;
			normal[axis2] *= scale;
			normal[axis3] = 0.0f;
		} else {
			depth = 0.0f;
			normal.Set(EdgeNormals[index]);
		}
		depth = radius - depth;
		position[axis1] = halfSize[axis1] * FaceNormals[face1][axis1];
		position[axis2] = halfSize[axis2] * FaceNormals[face2][axis2];
		position[axis3] = local[axis3];
		break;
	}
	case 2: {
		int axis1 = index / 2;
		int axis2 = (axis1 + 1) % 3;
		int axis3 = (axis2 + 1) % 3;
		position[axis1] = FaceNormals[index][axis1] * halfSize[axis1];
		position[axis2] = local[axis2];
		position[axis3] = local[axis3];
		normal.Set(FaceNormals[index]);
		depth = radius - (float)fabs(local[axis1]) + halfSize[axis1];
		break;
	}
	case -1: {
		// The center is inside of the box: out through the nearest face.
		int axis1 = FUN_0060fbc0(halfSize.x - (float)fabs(local.x), halfSize.y - (float)fabs(local.y), halfSize.z - (float)fabs(local.z));
		int axis2 = (axis1 + 1) % 3;
		int axis3 = (axis2 + 1) % 3;
		normal[axis1] = local[axis1] > 0.0f ? 1.0f : -1.0f;
		normal[axis2] = 0.0f;
		normal[axis3] = 0.0f;
		position[axis1] = normal[axis1] * halfSize[axis1];
		position[axis2] = local[axis2];
		position[axis3] = local[axis3];
		depth = halfSize[axis1] - (float)fabs(local[axis1]) + radius;
		break;
	}
	}
	if (IsOffset)
		position.Add(Offset);
	return true;
}

// Cuts the line from start to end off at the point where it goes through a side of the box, and finds the part of the box
// that is the nearest one to what is left. If keepOutside is set, the piece outside of the box stays.
// 9 variants. Differs in the place of one block (end.Set(point) with a second test of isStartNearer, at the end of the function in retail) and in the order of the terms of two sums of center.Average.
// 0x005A8470
void ClipToFace(float t, int face, Vector3 &halfSize, float margin, Vector3 &start, Vector3 &end, Vector3 &direction, int *type,
	int *index, bool keepOutside)
{
	Vector3 point(start);
	point.AddScaled(direction, t);
	int axis1 = face / 2;
	int axis2 = (axis1 + 1) % 3;
	Vector3 distance;
	distance.Abs(point);
	int axis3 = (axis2 + 1) % 3;
	bool isInside, isStartNearer;
	if (distance[axis2] >= halfSize[axis2]) {
		if (distance[axis3] < halfSize[axis3]) {
			isStartNearer = fabsf(start[axis2]) < fabsf(end[axis2]);
			isInside = distance[axis2] < halfSize[axis2] + margin;
		} else {
			isStartNearer = Vector2(start[axis2], start[axis3]).Mag2() < Vector2(end[axis2], end[axis3]).Mag2();
			Vector2 side(distance[axis2], distance[axis3]);
			Vector2 corner(halfSize[axis2], halfSize[axis3]);
			float radius = corner.Mag() + margin;
			isInside = side.Mag2() < radius * radius;
		}
	} else if (distance[axis3] >= halfSize[axis3]) {
		isStartNearer = fabsf(start[axis3]) < fabsf(end[axis3]);
		isInside = distance[axis3] < halfSize[axis3] + margin;
	} else {
		isStartNearer = fabsf(start[axis1]) < fabsf(end[axis1]);
		isInside = true;
	}
	if ((keepOutside && isInside) || isStartNearer)
		end.Set(point);
	else
		start.Set(point);
	direction.Subtract(end, start);
	Vector3 center;
	center.Average(start, end);
	FindNearestPart(halfSize, center, type, index);
	if (*type == -1 && !keepOutside) {
		// Both ends are inside.
		int face1 = FindNearestFace(halfSize, start);
		int face2 = FindNearestFace(halfSize, end);
		if (face1 == face2) {
			*type = 2;
			*index = face1;
			return;
		}
		if ((face2 == face1 + 1 && face1 % 2 == 0) || (face1 == face2 + 1 && face2 % 2 == 0)) {
			// Opposite faces: the nearest one of the others.
			float best = FLT_MAX;
			int nearest = 0;
			float low, high, depth;
			if (start.x > end.x) {
				high = start.x;
				low = end.x;
			} else {
				high = end.x;
				low = start.x;
			}
			if (face1 != 0 && face2 != 0) {
				depth = halfSize.x - low;
				if (depth < best) {
					best = depth;
					nearest = 0;
				}
			}
			if (face1 != 1 && face2 != 1) {
				depth = halfSize.x + high;
				if (depth < best) {
					best = depth;
					nearest = 1;
				}
			}
			if (start.y > end.y) {
				high = start.y;
				low = end.y;
			} else {
				high = end.y;
				low = start.y;
			}
			if (face1 != 2 && face2 != 2) {
				depth = halfSize.y - low;
				if (depth < best) {
					best = depth;
					nearest = 2;
				}
			}
			if (face1 != 3 && face2 != 3) {
				depth = halfSize.y + high;
				if (depth < best) {
					best = depth;
					nearest = 3;
				}
			}
			if (start.z > end.z) {
				high = start.z;
				low = end.z;
			} else {
				high = end.z;
				low = start.z;
			}
			if (face1 != 4 && face2 != 4) {
				depth = halfSize.z - low;
				if (depth < best) {
					best = depth;
					nearest = 4;
				}
			}
			if (face1 != 5 && face2 != 5) {
				depth = halfSize.z + high;
				if (depth < best) {
					best = depth;
					nearest = 5;
				}
			}
			*type = 2;
			*index = nearest;
			return;
		}
		float start2 = halfSize[axis2] - fabsf(start[axis2]);
		float start3 = halfSize[axis3] - fabsf(start[axis3]);
		float end2 = halfSize[axis2] - fabsf(end[axis2]);
		float end3 = halfSize[axis3] - fabsf(end[axis3]);
		if (start.Dist(end) > fabsf(start2 * start2 + start3 * start3 - (end2 * end2 + end3 * end3))) {
			*type = 1;
			*index = FindEdge(face1, face2);
			return;
		}
		*type = 2;
		axis1 = face1 / 2;
		axis2 = face2 / 2;
		float depth1 = halfSize[axis1] - Min(fabsf(start[axis1]), fabsf(end[axis1]));
		float depth2 = halfSize[axis2] - Min(fabsf(start[axis2]), fabsf(end[axis2]));
		if (depth1 < depth2)
			*index = face1;
		else
			*index = face2;
	}
}

// 10 variants: 1,157 instructions, 1,160 in retail; 391 lines of the diff differ, nearly all of them the order of terms or of loads, and one store.
// HasSameSign of boundpolyhedron.cpp is (~a ^ b); here (a ^ ~b) gives the order of retail.
#include "core/output.h"
#include "data/timemgr.h"
inline int GetSignBit(const float &value) { return *(unsigned int *)&value >> 31; }
inline bool HasSameSign(float a, float b) { return (GetSignBit(a) ^ ~GetSignBit(b)) & 1; }
void FUN_005bd9d0(const Vector3 &startA, const Vector3 &endA, const Vector3 &directionA, const Vector3 &startB, const Vector3 &endB,
	const Vector3 &directionB, Vector3 &normal, Vector3 &positionA, Vector3 &positionB, float *distance, bool *isHit);
bool IsBetterImpact(const Vector3 &point, const Vector3 &normal, float depth, const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b,
	const Matrix34 &lastB, float tolerance);
static int NumBoxImpacts;                // -1 if the boxes are apart
static float BestTime;
static float MaxTime;

// The vertices of one box in the other. 0x005A9F70, our name.
void FindBoxVertexImpacts(const Vector3 &halfSize, const Vector3 &lastOffset, const Vector3 &offset, phImpact *impact, bool isFirst,
	const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b, const Matrix34 &lastB, float tolerance);

// 0x005ADA70
bool phBoundBox::TestImpactBox(phImpact *impact)
{
	if (phImpact::MaxContacts - impact->NumContacts < 8) {
		Warningf("phBoundBox::FindImpactsToBox() exceeded MAX_NUM_IMPACTS\n");
		return false;
	}
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	const Matrix34 &lastA = impact->LastMatrixA;
	const Matrix34 &lastB = impact->LastMatrixB;
	Vector3 offset;
	offset.Set(matrixB.d);
	offset.Subtract(matrixA.d);
	AxisCosine[0][0] = matrixA.a.Dot(matrixB.a);
	AxisCosine[0][1] = matrixA.a.Dot(matrixB.b);
	AxisCosine[0][2] = matrixA.a.Dot(matrixB.c);
	AxisCosine[1][0] = matrixA.b.Dot(matrixB.a);
	AxisCosine[1][1] = matrixA.b.Dot(matrixB.b);
	AxisCosine[1][2] = matrixA.b.Dot(matrixB.c);
	AxisCosine[2][0] = matrixA.c.Dot(matrixB.a);
	AxisCosine[2][1] = matrixA.c.Dot(matrixB.b);
	AxisCosine[2][2] = matrixA.c.Dot(matrixB.c);
	memset(EdgePairs, 0, sizeof(EdgePairs));
	MaxTime = datTimeManager::GetSeconds() * 1.5f;

	// The center of this box from the other one, now and before the last step.
	Vector3 lastCenter, center, temp, world;
	center.Negate(offset);
	lastCenter.Set(lastA.d);
	lastCenter.Subtract(lastB.d);
	if (IsOffset) {
		matrixA.Transform3x3(Offset, world);
		center.Add(world);
		lastA.Transform3x3(Offset, world);
		lastCenter.Add(world);
	}
	matrixB.UnTransform3x3(center, temp);
	center.Set(temp);
	lastB.UnTransform3x3(lastCenter, temp);
	lastCenter.Set(temp);
	if (boundB->IsOffset) {
		center.Subtract(boundB->Offset);
		lastCenter.Subtract(boundB->Offset);
	}
	Vector3 halfSizeA(Max);
	if (IsOffset)
		halfSizeA.Subtract(Offset);
	Vector3 halfSizeB(boundB->Max);
	if (boundB->IsOffset)
		halfSizeB.Subtract(boundB->Offset);
	SetOtherBox(halfSizeA, center, true);

	int numFree = 0;
	for (int i = 0; i < 3; i++) {
		for (int j = 0; j < 3; j++) {
			int *used = &AxisUsed[i][j];
			GetAxisSign(AxisCosine[i][j], used, &AxisSign[i][j]);
			if (*used == 0)
				numFree++;
		}
	}
	if (numFree == 2) {
		UseBestAxis();
	} else if (numFree == 3) {
		UseBestAxis();
		UseBestAxis();
	} else if (numFree == 4) {
		if (!HasFreeAxes()) {
			UseBestAxis();
			UseBestAxis();
			UseBestAxis();
		}
	} else if (numFree == 5) {
		UseBestFreeAxis();
	}

	NumBoxImpacts = 0;
	temp.Zero();
	if (boundB->IsOffset)
		temp.Set(boundB->Offset);
	FindBoxVertexImpacts(halfSizeB, lastCenter, temp, impact, true, matrixA, lastA, matrixB, lastB,
		impact->Tolerance);
	if (NumBoxImpacts == -1) {
		impact->NumContacts = impact->NumOldContacts;
		return false;
	}
	// The same for the other box, seen from this one.
	matrixB.Transform3x3(center, temp);
	matrixA.UnTransform3x3(temp, center);
	lastB.Transform3x3(lastCenter, temp);
	lastA.UnTransform3x3(temp, lastCenter);
	center.Negate();
	lastCenter.Negate();
	SetOtherBox(halfSizeB, center, false);
	temp.Zero();
	if (IsOffset)
		temp.Set(Offset);
	FindBoxVertexImpacts(halfSizeA, lastCenter, temp, impact, false, matrixB, lastB, matrixA, lastA,
		impact->Tolerance);
	if (NumBoxImpacts == -1) {
		impact->NumContacts = impact->NumOldContacts;
		return false;
	}

	Vector3 otherNormals[6];
	otherNormals[0].Set(OtherAxes[0]);
	otherNormals[1].Negate(OtherAxes[0]);
	otherNormals[2].Set(OtherAxes[1]);
	otherNormals[3].Negate(OtherAxes[1]);
	otherNormals[4].Set(OtherAxes[2]);
	otherNormals[5].Negate(OtherAxes[2]);
	for (int edgeA = 0; edgeA < 12; edgeA++) {
		for (int edgeB = 0; edgeB < 12; edgeB++) {
			if (EdgePairs[edgeA][edgeB] != 3)
				continue;
			temp.Set(Max);
			if (IsOffset)
				temp.Subtract(Offset);
			int vertexA1 = EdgeVertices[edgeA].Vertex1;
			int vertexA2 = EdgeVertices[edgeA].Vertex2;
			Vector3 directionA;
			directionA.Subtract(VertexNormals[vertexA2], VertexNormals[vertexA1]);
			directionA.Multiply(temp);
			int faceB1 = EdgeFaces[edgeB][0];
			int faceB2 = EdgeFaces[edgeB][1];
			if (HasSameSign(directionA.Dot(otherNormals[faceB1]), directionA.Dot(otherNormals[faceB2])))
				continue;
			const Vector3 &normalA1 = FaceNormals[EdgeFaces[edgeA][0]];
			const Vector3 &normalA2 = FaceNormals[EdgeFaces[edgeA][1]];
			int vertexB1 = EdgeVertices[edgeB].Vertex1;
			int vertexB2 = EdgeVertices[edgeB].Vertex2;
			Vector3 directionB;
			directionB.Subtract(OtherVertices[vertexB2], OtherVertices[vertexB1]);
			if (HasSameSign(directionB.Dot(normalA1), directionB.Dot(normalA2)))
				continue;
			Vector3 positionA;
			positionA.Add(normalA2, normalA1);
			temp.Add(otherNormals[faceB2], otherNormals[faceB1]);
			if (positionA.Dot(temp) >= 0.0f)
				continue;
			temp.Set(Max);
			if (IsOffset)
				temp.Subtract(Offset);
			Vector3 startA, endA;
			startA.Multiply(temp, VertexNormals[vertexA1]);
			endA.Multiply(temp, VertexNormals[vertexA2]);
			Vector3 normal;
			float depth;
			bool isHit;
			FUN_005bd9d0(startA, endA, directionA, OtherVertices[vertexB1], OtherVertices[vertexB2], directionB, normal, positionA, temp, &depth, &isHit);
			if (!isHit)
				continue;
			if (normal.Dot(otherNormals[faceB1]) > 0.0f) {
				if (normal.Dot(otherNormals[faceB2]) > 0.0f) {
					impact->NumContacts = impact->NumOldContacts;
					return false;
				}
				continue;
			}
			if (normal.Dot(otherNormals[faceB2]) > 0.0f)
				continue;
			if (normal.Dot(center) <= 0.0f)
				continue;
			temp.AddScaled(normal, depth * 0.5f);
			if (IsOffset)
				temp.Add(Offset);
			matrixA.Transform(temp, positionA);
			normal.Negate();
			matrixA.Transform3x3(normal, world);
			if (IsBetterImpact(positionA, world, depth, matrixA, lastA, matrixB, lastB, impact->Tolerance)) {
				impact->NumContacts = impact->NumOldContacts;
				impact->AddContact(positionA, positionA, world, depth, phImpactContact::EDGE_EDGE, edgeA, edgeB);
				NumBoxImpacts = 1;
			}
		}
	}
	int last = impact->NumContacts;
	for (int i = impact->NumOldContacts; i < last; i++) {
		phImpactContact &contact = impact->Contacts[i];
		Vector3 half;
		half.Scale(contact.Normal, contact.Depth * 0.5f);
		contact.PositionA.Subtract(half);
		contact.PositionB.Add(half);
	}
	return impact->NumContacts > impact->NumOldContacts;
}

// 10 variants (one did not compile): 1,436 instructions, 1,431 in retail; 783 lines of the diff differ, most of them because of registers: retail keeps this in edi and
// the zero and the first counter in ecx, ours this in ecx and the zero in edx. Retail also has radius - depth before radius + depth in both places.
// Vector3 has no operator[] for a const vector, so the component of axis is taken with a pointer here. t has its address taken, that is why it is in memory everywhere.
#include "ph/collisionprim.h"
// Of phCollisionPrim, in docs/wip/collisionprim.cpp.
bool SweptSphereToEdge(const Vector3 &center, const Vector3 &axis, const Vector3 &end, const Vector3 &start, const Vector3 &edge, float radius,
	float length, const Vector3 &polygonNormal, float minCosine, float &depth, Vector3 &position, Vector3 &normal);
inline int GetSignBit(const float &value) { return *(unsigned int *)&value >> 31; }
inline bool HasSameSign(float a, float b) { return (GetSignBit(a) ^ ~GetSignBit(b)) & 1; }

void FindNearestPart(const Vector3 &halfSize, const Vector3 &point, int *type, int *index);
void ClipToFace(float t, int face, Vector3 &halfSize, float margin, Vector3 &start, Vector3 &end, Vector3 &direction, int *type,
	int *index, bool keepOutside);

// A sphere that moves along an axis (isSweep), or a capsule. The line is cut off at the sides of the box until one part of the box
// is the nearest one to what is left.
// 0x005AC320
bool phBoundBox::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Vector3 halfSize(Max);
	Vector3 local(center);
	if (IsOffset) {
		halfSize.Subtract(Offset);
		local.Subtract(Offset);
	}
	// Where the line goes through the planes of the faces.
	float times[6];
	int faces[6];
	int count = 0;
	float inverse, time, t;
	if (axis.x != 0.0f) {
		inverse = 1.0f / axis.x;
		time = (halfSize.x - local.x) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 0;
			count++;
		}
		t = (-halfSize.x - local.x) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 1;
			count++;
		}
	}
	if (axis.y != 0.0f) {
		inverse = 1.0f / axis.y;
		time = (halfSize.y - local.y) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 2;
			count++;
		}
		t = (-halfSize.y - local.y) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 3;
			count++;
		}
	}
	if (axis.z != 0.0f) {
		inverse = 1.0f / axis.z;
		time = (halfSize.z - local.z) * inverse;
		if (time >= 0.0f && time <= 1.0f) {
			times[count] = time;
			faces[count] = 4;
			count++;
		}
		t = (-halfSize.z - local.z) * inverse;
		if (t >= 0.0f && t <= 1.0f) {
			times[count] = t;
			faces[count] = 5;
			count++;
		}
	}
	Vector3 start(local);
	Vector3 direction(axis);
	Vector3 end;
	end.Add(local, direction);
	int type = 0;
	int index = 0;
	switch (count) {
	default: {
		// How far each of the points is outside of the sides of its face, negative if it is on the face.
		float distances[6];
		float firstTime = 2.0f;
		int i;
		for (i = 0; i < count; i++) {
			int axis1 = (faces[i] / 2 + 1) % 3;
			Vector3 point;
			time = times[i];
			point.x = fabsf(local.x + axis.x * time);
			point.y = fabsf(local.y + axis.y * time);
			point.z = fabsf(local.z + axis.z * time);
			int axis2 = (axis1 + 1) % 3;
			if (point[axis1] <= halfSize[axis1]) {
				if (point[axis2] > halfSize[axis2]) {
					distances[i] = point[axis2] - halfSize[axis2];
				} else {
					distances[i] = point[axis1] - halfSize[axis1];
					float distance = point[axis2] - halfSize[axis2];
					if (fabsf(distance) < fabsf(distances[i]))
						distances[i] = distance;
				}
			} else {
				if (point[axis2] > halfSize[axis2]) {
					float distance1 = point[axis1] - halfSize[axis1];
					float distance2 = point[axis2] - halfSize[axis2];
					distances[i] = sqrtf(distance1 * distance1 + distance2 * distance2);
				} else {
					distances[i] = point[axis1] - halfSize[axis1];
				}
			}
			if (isSweep && distances[i] < radius && firstTime > times[i])
				firstTime = times[i];
		}
		int best = -1;
		for (i = 0; i < count; i++) {
			if (isSweep) {
				if ((best == -1 && firstTime >= times[i])
					|| (distances[i] < distances[best] && distances[i] > radius && firstTime > times[i]
						&& (distances[best] > radius || times[i] < times[best]))
					|| (times[i] < times[best] && distances[best] < radius))
					best = i;
			} else if (best == -1 || distances[i] < distances[best]) {
				best = i;
			}
		}
		// The piece of the line between the next points on both sides.
		t = 0.0f;
		float endTime = 1.0f;
		for (i = 0; i < count; i++) {
			if (i != best) {
				if (times[i] < times[best] && times[i] > t)
					t = times[i];
				else if (times[i] > times[best] && endTime > times[i])
					endTime = times[i];
			}
		}
		start.AddScaled(local, axis, t);
		end.AddScaled(local, axis, endTime);
		direction.Subtract(end, start);
		t = (times[best] - t) / (endTime - t);
		ClipToFace(t, faces[best], halfSize, radius, start, end, direction, &type, &index,
			isSweep);
		break;
	}
	case 1:
		ClipToFace(times[0], faces[0], halfSize, radius, start, end, direction, &type, &index, isSweep);
		break;
	case 0:
		position.AddScaled(local, axis, 0.5f);
		FindNearestPart(halfSize, position, &type, &index);
		break;
	}
	switch (type) {
	case 2: {
		int axis1 = index / 2;
		if (isSweep && fabsf(start[axis1]) < radius + halfSize[axis1])
			return false;
		position.Set(local);
		if (fabsf(start[axis1]) > fabsf(end[axis1]))
			position.Add(axis);
		normal.Set(FaceNormals[index]);
		position.SubtractScaled(normal, radius);
		if (HasSameSign(normal[axis1], position[axis1]))
			depth = halfSize[axis1] - fabsf(position[axis1]);
		else
			depth = halfSize[axis1] + fabsf(position[axis1]);
		if (depth < 0.0f)
			return false;
		if (isSweep) {
			depth /= fabsf((&axis.x)[axis1]);
			position.SubtractScaled(axis, depth);
			if (fabsf(start[axis1]) < fabsf(position[axis1]))
				return false;
			Vector3 moved;
			moved.Subtract(position, local);
			if (moved.Dot(axis) < 0.0f)
				return false;
			depth *= length;
		} else {
			position.AddScaled(normal, depth);
		}
		break;
	}
	case 1: {
		Vector3 vertex(UnitVertices[Edges[index].Vertex1]);
		Vector3 size;
		size.Scale(halfSize, 2.0f);
		vertex.Multiply(size);
		Vector3 edge(UnitVertices[Edges[index].Vertex2]);
		edge.Multiply(size);
		edge.Subtract(vertex);
		if (isSweep) {
			if (!SweptSphereToEdge(start, direction, end, vertex, edge, radius, direction.Mag(), EdgeNormals[index],
				0.70710678f, depth, position, normal))
				return false;
			Vector3 moved;
			moved.Subtract(end, local);
			depth = length - moved.Mag() + depth;
		} else {
			float t2;
			FUN_006114c0(start, direction, vertex, edge, &t, &t2);
			position.AddScaled(start, direction, t);
			normal.AddScaled(vertex, edge, t2);
			normal.Negate();
			normal.Add(position);
			float distance2 = normal.Mag2();
			depth = distance2;
			bool isInside;
			if (distance2 > 1e-12f) {
				if (!(position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
					|| position.z > halfSize.z || -halfSize.z > position.z)) {
					isInside = true;
					normal.Negate();
				} else {
					isInside = false;
					if (distance2 > radius * radius)
						return false;
				}
				depth = sqrtf(depth);
				normal.InvScale(depth);
			} else {
				isInside = false;
				normal.Cross(axis, edge);
				normal.Normalize();
				if (normal.Dot(position) < 0.0f)
					normal.Negate();
			}
			if (!isInside)
				position.SubtractScaled(normal, depth);
			else
				position.AddScaled(normal, depth);
			if (position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
				|| position.z > halfSize.z || -halfSize.z > position.z)
				depth = radius - depth;
			else
				depth = radius + depth;
		}
		break;
	}
	case 0: {
		Vector3 vertex(UnitVertices[index]);
		if (isSweep && vertex.Dot(axis) > 0.0f)
			return false;
		vertex.Multiply(halfSize);
		vertex.Scale(2.0f);
		if (isSweep) {
			Vector3 unit;
			unit.Normalize(direction);
			Vector3 last;
			last.Add(local, axis);
			if (!phCollisionPrim::SweptSphereToPoint(start, unit, last, radius * radius, vertex, depth, position, normal))
				return false;
		} else {
			time = FindTValueSegToPoint(start, direction, vertex);
			position.AddScaled(start, direction, time);
			normal.Subtract(position, vertex);
			float distance2 = normal.Mag2();
			depth = distance2;
			if (radius * radius < distance2)
				return false;
			if (distance2 > 0.0f) {
				depth = sqrtf(distance2);
				normal.InvScale(depth);
				if (position.x > halfSize.x || -halfSize.x > position.x || position.y > halfSize.y || -halfSize.y > position.y
					|| position.z > halfSize.z || -halfSize.z > position.z)
					depth = radius - depth;
				else
					depth = radius + depth;
			} else {
				depth = radius;
				normal.Scale(VertexNormals[index], 0.57735026919f);
			}
			position.SubtractScaled(normal, radius - depth);
		}
		break;
	}
	default:
		return false;
	}
	if (IsOffset)
		position.Add(Offset);
	return true;
}

// 10 variants (one did not compile): 1,823 instructions, 1,805 in retail, frame 0x320, in retail 0x324. The blocks up to the loop over the corners are equal.
// In retail the cases CROSSING and VERTEXA of that loop share the code after pointA, here each has its own, and that moves the registers of all that follows.
// In the edge case retail keeps vertex in esi and vertex2 in ebp, here the address of OtherVertices[vertex] is in ebp.
// It uses private tables, so it is a static member: add it to boundbox.h. SignVertices is at 0x0065353C.
#include "ph/polyintersect.h"
bool IsBetterImpact(const Vector3 &point, const Vector3 &normal, float depth, const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b,
	const Matrix34 &lastB, float tolerance);
static int NumBoxImpacts;                // -1 if the boxes are apart

// The vertex with these signs: 1 if x is positive, 2 for y and 4 for z.
static const int SignVertices[8] = { 6, 7, 5, 4, 2, 3, 1, 0 };

// Tests the vertices of the other box with the faces of this one. lastOffset is where the other box was, offset the center of this one.
// 0x005A9F70
void phBoundBox::FindBoxVertexImpacts(const Vector3 &halfSize, const Vector3 &lastOffset, const Vector3 &offset, phImpact *impact, bool isFirst,
	const Matrix34 &a, const Matrix34 &lastA, const Matrix34 &b, const Matrix34 &lastB, float tolerance)
{
	Vector3 impactNormal(0.0f, 1.0f, 0.0f);
	Vector3 position(0.0f, 0.0f, 0.0f);
	for (int face = 0; face < 6; face++) {
		Vector3 normal;
		normal.Set(FaceNormals[face]);
		if (normal.Dot(lastOffset) <= 0.0f)
			continue;
		// The vertex that is the furthest inside, and the axes of the other box that are not parallel to the face.
		int sign = -1;
		bool isPositive = true;
		if (face & 1) {
			sign = 1;
			isPositive = false;
		}
		int axis = face >> 1;
		int x, y, z;
		bool signX, signY, signZ;
		if (isFirst) {
			x = AxisUsed[0][axis] * sign;
			y = AxisUsed[1][axis] * sign;
			z = AxisUsed[2][axis] * sign;
			signX = (AxisSign[0][axis] >= 0) ^ isPositive;
			signY = (AxisSign[1][axis] >= 0) ^ isPositive;
			signZ = (AxisSign[2][axis] >= 0) ^ isPositive;
		} else {
			x = AxisUsed[axis][0] * sign;
			y = AxisUsed[axis][1] * sign;
			z = AxisUsed[axis][2] * sign;
			signX = (AxisSign[axis][0] >= 0) ^ isPositive;
			signY = (AxisSign[axis][1] >= 0) ^ isPositive;
			signZ = (AxisSign[axis][2] >= 0) ^ isPositive;
		}
		int vertex = SignVertices[signX + (signY + signZ * 2) * 2];
		Vector3 point;
		point.Set(OtherVertices[vertex]);
		float depth = fabsf(normal.Dot(halfSize)) - point.Dot(normal);
		if (depth < 0.0f) {
			NumBoxImpacts = -1;
			return;
		}

		Vector3 temp;
		if (x * y * z != 0) {
			// Only a vertex touches the face.
			if (((face == 0 || face == 1) && fabsf(point.y) <= halfSize.y && fabsf(point.z) <= halfSize.z)
				|| ((face == 2 || face == 3) && fabsf(point.x) <= halfSize.x && fabsf(point.z) <= halfSize.z)
				|| ((face == 4 || face == 5) && fabsf(point.x) <= halfSize.x && fabsf(point.y) <= halfSize.y)) {
				temp.Set(normal);
				b.Transform3x3(temp, normal);
				temp.Scale(depth * 0.5f);
				temp.Add(point);
				temp.Add(offset);
				b.Transform(temp, position);
				if (IsBetterImpact(position, normal, depth, a, lastA, b, lastB, tolerance)) {
					Vector3 contactNormal;
					int type, indexA, indexB;
					contactNormal.Set(normal);
					if (isFirst) {
						type = 1;
						indexA = vertex;
						indexB = face;
					} else {
						contactNormal.Negate();
						type = 2;
						indexA = face;
						indexB = vertex;
					}
					impact->NumContacts = impact->NumOldContacts;
					impact->AddContact(position, position, contactNormal, depth, type, indexA, indexB);
					NumBoxImpacts = 1;
				} else {
					// An original bug: the normal is in world space here, the vertices are not.
					float extent = fabsf(normal.Dot(halfSize));
					for (int i = 0; i < 8; i++) {
						if (i != vertex && extent > normal.Dot(OtherVertices[i]))
							MarkVertexFace(i, face, isFirst);
					}
				}
			}
			MarkVertexFace(vertex, face, isFirst);
		} else if (x * y == 0 && y * z == 0 && x * z == 0) {
			// Two faces. Only tested for one of the boxes, the result is the same.
			MarkVertexFace(vertex, face, isFirst);
			if (!isFirst)
				continue;
			Vector3 positions[8];
			Vector3 otherNormal(0.0f, 1.0f, 0.0f);
			Vector3 vertices[8];
			Vector2 pointsA[4];
			Vector2 pointsB[4];
			vertices[0].Multiply(VertexNormals[0], halfSize);
			vertices[1].Multiply(VertexNormals[1], halfSize);
			vertices[2].Multiply(VertexNormals[2], halfSize);
			vertices[3].Multiply(VertexNormals[3], halfSize);
			vertices[4].Negate(vertices[2]);
			vertices[5].Negate(vertices[3]);
			vertices[6].Negate(vertices[0]);
			vertices[7].Negate(vertices[1]);
			int otherFace = -1;
			if (x == 1) {
				otherFace = 0;
				otherNormal.Set(OtherAxes[0]);
			} else if (x == -1) {
				otherFace = 1;
				otherNormal.Negate(OtherAxes[0]);
			} else if (y == 1) {
				otherFace = 2;
				otherNormal.Set(OtherAxes[1]);
			} else if (y == -1) {
				otherFace = 3;
				otherNormal.Negate(OtherAxes[1]);
			} else if (z == 1) {
				otherFace = 4;
				otherNormal.Set(OtherAxes[2]);
			} else if (z == -1) {
				otherFace = 5;
				otherNormal.Negate(OtherAxes[2]);
			}
			int i;
			for (i = 0; i < 4; i++) {
				OtherVertices[QuadVertices[otherFace][i]].GetVector2(face, pointsA[i]);
				vertices[QuadVertices[face][3 - i]].GetVector2(face, pointsB[i]);
				MarkEdgeFace(FaceEdges[otherFace][i], face);
			}
			phPolyIntersection corners[8];
			int numCorners = phIntersectPolygons(4, pointsA, 4, pointsB, corners);
			if (numCorners == 0)
				continue;
			float depths[8];
			int indicesA[8], indicesB[8], types[8];
			int count = 0;
			bool isInside = false;
			for (i = 0; i < numCorners; i++) {
				Vector3 pointA, pointB;
				if (corners[i].Type == phPolyIntersection::CROSSING) {
					int index = corners[i].IndexA;
					int next = index + 1;
					if (next == 4)
						next = 0;
					pointA.Subtract(OtherVertices[QuadVertices[otherFace][next]], OtherVertices[QuadVertices[otherFace][index]]);
					pointA.Scale(corners[i].TA);
					pointA.Add(OtherVertices[QuadVertices[otherFace][index]]);
					pointB.Set(vertices[QuadVertices[face][0]]);
					pointB.Subtract(pointA);
					depth = pointB.Dot(normal);
					if (depth >= 0.0f) {
						position.Set(pointA);
						impactNormal.Set(normal);
						isInside = true;
					} else {
						isInside = false;
					}
				} else if (corners[i].Type == phPolyIntersection::VERTEXA) {
					pointA.Set(OtherVertices[QuadVertices[otherFace][corners[i].IndexA]]);
					pointB.Set(vertices[QuadVertices[face][0]]);
					pointB.Subtract(pointA);
					depth = pointB.Dot(normal);
					if (depth >= 0.0f) {
						position.Set(pointA);
						impactNormal.Set(normal);
						isInside = true;
					} else {
						isInside = false;
					}
				} else if (corners[i].Type == phPolyIntersection::VERTEXB) {
					pointA.Set(OtherVertices[QuadVertices[otherFace][0]]);
					pointB.Set(vertices[QuadVertices[face][3 - corners[i].IndexB]]);
					pointA.Subtract(pointB);
					depth = pointA.Dot(otherNormal);
					if (depth >= 0.0f) {
						position.Set(pointB);
						impactNormal.Set(otherNormal);
						isInside = true;
					} else {
						isInside = false;
					}
				}
				if (isInside) {
					depths[count] = depth;
					positions[count].Set(position);
					positions[count].AddScaled(impactNormal, depth * 0.5f);
					positions[count].Add(offset);
					types[count] = corners[i].Type;
					if (corners[i].Type == phPolyIntersection::CROSSING) {
						indicesA[count] = FaceEdges[otherFace][corners[i].IndexA];
						if (corners[i].IndexB == 0)
							indicesB[count] = FaceEdges[face][2];
						else if (corners[i].IndexB == 2)
							indicesB[count] = FaceEdges[face][0];
						else
							indicesB[count] = FaceEdges[face][corners[i].IndexB];
					} else if (corners[i].Type == phPolyIntersection::VERTEXA) {
						indicesA[count] = QuadVertices[otherFace][corners[i].IndexA];
						indicesB[count] = face;
					} else if (corners[i].Type == phPolyIntersection::VERTEXB) {
						indicesA[count] = otherFace;
						indicesB[count] = QuadVertices[face][3 - corners[i].IndexB];
					}
					count++;
				}
			}
			if (count == 0) {
				NumBoxImpacts = -1;
				return;
			}

			// The test is for the mean of all points.
			float totalDepth = depths[0];
			position.Set(positions[0]);
			for (i = 1; i < count; i++) {
				totalDepth += depths[i];
				position.Add(positions[i]);
			}
			float share = 1.0f / count;
			Vector3 local;
			local.Set(normal);
			b.Transform3x3(local, normal);
			local.Scale(position, share);
			b.Transform(local, position);
			if (IsBetterImpact(position, normal, totalDepth * share, a, lastA, b, lastB, tolerance)) {
				b.Transform3x3(otherNormal, impactNormal);
				impact->NumContacts = impact->NumOldContacts;
				for (i = 0; i < count; i++) {
					Vector3 contactPosition, contactNormal;
					b.Transform(positions[i], contactPosition);
					if (types[i] == phPolyIntersection::VERTEXB)
						contactNormal.Negate(impactNormal);
					else
						contactNormal.Set(normal);
					impact->AddContact(contactPosition, contactPosition, contactNormal, depths[i], types[i], indicesA[i], indicesB[i]);
				}
				NumBoxImpacts = count;
			}
		} else {
			// An edge.
			int edge;
			if (x == 1) {
				if (y == 1)
					edge = 8;
				else if (y == 0)
					edge = z == 1 ? 3 : 7;
				else
					edge = 11;
			} else if (x == 0) {
				if (y == 1)
					edge = z == 1 ? 0 : 4;
				else
					edge = z == 1 ? 2 : 6;
			} else {
				if (y == 1)
					edge = 9;
				else if (y == 0)
					edge = z == 1 ? 1 : 5;
				else
					edge = 10;
			}
			MarkEdgeFace(edge, face, isFirst);
			int vertex2 = EdgeVertices[edge].Vertex1;
			if (vertex2 == vertex)
				vertex2 = EdgeVertices[edge].Vertex2;
			Vector3 direction;
			direction.Subtract(OtherVertices[vertex2], OtherVertices[vertex]);
			float t1, t2;
			int side1, side2;
			if (!FUN_00610f40(OtherVertices[vertex], direction, normal, halfSize, &t1, &t2, &side1, &side2)) {
				MarkVertexFace(vertex, face, isFirst);
				MarkVertexFace(vertex2, face, isFirst);
				continue;
			}
			if (t1 < 0.0f)
				t1 = 0.0f;
			if (t2 > 1.0f)
				t2 = 1.0f;
			Vector3 point1, point2;
			point1.Scale(direction, t1);
			point1.Add(OtherVertices[vertex]);
			point2.Scale(direction, t2);
			point2.Add(OtherVertices[vertex]);
			float extent = fabsf(normal.Dot(halfSize));
			float depth2 = extent - point2.Dot(normal);
			float depth1 = extent - point1.Dot(normal);
			if (depth1 >= 0.0f) {
				temp.Set(normal);
				b.Transform3x3(temp, normal);
				temp.Scale(depth1 * 0.5f);
				temp.Add(point1);
				temp.Add(offset);
				b.Transform(temp, point1);
				if (depth2 >= 0.0f) {
					temp.Add(point2, offset);
					b.Transform(temp, point2);
					point2.AddScaled(normal, depth2 * 0.5f);
					position.Add(point2, point1);
					position.Scale(0.5f);
					if (!IsBetterImpact(position, normal, (depth2 + depth1) * 0.5f, a, lastA, b, lastB, tolerance))
						continue;
					Vector3 contactNormal;
					contactNormal.Set(normal);
					int type1, indexA1, indexB1;
					if (t1 == 0.0f) {
						if (isFirst) {
							type1 = 1;
							indexA1 = vertex;
							indexB1 = face;
						} else {
							contactNormal.Negate();
							type1 = 2;
							indexA1 = face;
							indexB1 = vertex;
						}
						MarkVertexFace(vertex, face, isFirst);
					} else {
						type1 = 0;
						if (isFirst) {
							indexA1 = edge;
							indexB1 = FaceEdges[face][side1];
						} else {
							contactNormal.Negate();
							indexA1 = FaceEdges[face][side1];
							indexB1 = edge;
						}
					}
					if (t2 <= t1) {
						impact->NumContacts = impact->NumOldContacts;
						impact->AddContact(point1, point1, contactNormal, depth1, type1, indexA1, indexB1);
						NumBoxImpacts = 1;
					} else {
						int type2, indexA2, indexB2;
						if (t2 == 1.0f) {
							if (isFirst) {
								type2 = 1;
								indexA2 = vertex2;
								indexB2 = face;
							} else {
								type2 = 2;
								indexA2 = face;
								indexB2 = vertex2;
							}
							MarkVertexFace(vertex2, face, isFirst);
						} else {
							type2 = 0;
							if (isFirst) {
								indexA2 = edge;
								indexB2 = FaceEdges[face][side2];
							} else {
								indexA2 = FaceEdges[face][side2];
								indexB2 = edge;
							}
						}
						impact->NumContacts = impact->NumOldContacts;
						impact->AddContact(point1, point1, contactNormal, depth1, type1, indexA1, indexB1);
						impact->AddContact(point2, point2, contactNormal, depth2, type2, indexA2, indexB2);
						NumBoxImpacts = 2;
					}
				} else {
					Vector3 contactNormal;
					contactNormal.Set(normal);
					int type, indexA, indexB;
					if (t1 == 0.0f) {
						if (isFirst) {
							type = 1;
							indexA = vertex;
							indexB = face;
						} else {
							contactNormal.Negate();
							type = 2;
							indexA = face;
							indexB = vertex;
						}
						MarkVertexFace(vertex, face, isFirst);
					} else {
						type = 0;
						if (isFirst) {
							indexA = edge;
							indexB = FaceEdges[face][side1];
						} else {
							contactNormal.Negate();
							indexA = FaceEdges[face][side1];
							indexB = edge;
						}
					}
					if (!IsBetterImpact(point1, normal, depth1, a, lastA, b, lastB, tolerance))
						continue;
					impact->NumContacts = impact->NumOldContacts;
					impact->AddContact(point1, point1, contactNormal, depth1, type, indexA, indexB);
					NumBoxImpacts = 1;
				}
			} else if (depth2 >= 0.0f) {
				temp.Set(normal);
				b.Transform3x3(temp, normal);
				temp.Scale(depth2 * 0.5f);
				temp.Add(point2);
				temp.Add(offset);
				b.Transform(temp, point2);
				Vector3 contactNormal;
				contactNormal.Set(normal);
				int type, indexA, indexB;
				if (t2 == 1.0f) {
					if (isFirst) {
						type = 1;
						indexA = vertex2;
						indexB = face;
					} else {
						contactNormal.Negate();
						type = 2;
						indexA = face;
						indexB = vertex2;
					}
					MarkVertexFace(vertex2, face, isFirst);
				} else {
					type = 0;
					if (isFirst) {
						indexA = edge;
						indexB = FaceEdges[face][side2];
					} else {
						contactNormal.Negate();
						indexA = FaceEdges[face][side2];
						indexB = edge;
					}
				}
				if (!IsBetterImpact(point2, normal, depth2, a, lastA, b, lastB, tolerance))
					continue;
				impact->NumContacts = impact->NumOldContacts;
				impact->AddContact(point2, point2, contactNormal, depth2, type, indexA, indexB);
				NumBoxImpacts = 1;
			} else {
				NumBoxImpacts = -1;
				return;
			}
		}
	}
}
