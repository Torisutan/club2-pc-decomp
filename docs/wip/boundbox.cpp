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
