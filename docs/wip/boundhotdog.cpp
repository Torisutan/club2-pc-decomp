// Not exact yet, from src/age/ph/boundhotdog.cpp.

// 0x005CA980: 11 variants, one over the limit. As phBoundSphere(datResource &) and phBoundBox(datResource &): retail has the slot of
// the resource file in ecx (with GetSlot(reference), an inline function that returns Loaded[reference >> 14], it is edx), and it
// sets the vtable pointer between cmp and jle. Needs data/resource.h.
phBoundHotdog::phBoundHotdog(datResource &resource) : phBound(resource)
{
	resource.PlaceReference(Material, MAKE_MAGIC('P', 'M', 'T', '0'));
}

// 0x005CAB50: 5 variants. The z and x terms of the dot product are swapped, as in phBoundSphere::GetExtent.
float phBoundHotdog::GetExtent(const Vector3 &direction) const
{
	Vector3 unit(direction);
	unit.Normalize();
	return fabsf(direction.y) * Length * 0.5f + unit.Dot(Offset) + HotdogRadius;
}

// 0x005CABB0: 9 variants. The square of local.y and the registers of center and normal.
bool phBoundHotdog::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	float half = Length * 0.5f;
	Vector3 local(center);
	if (IsOffset)
		local.Subtract(Offset);
	float distance2;
	if (local.y > half) {
		local.y -= half;
		distance2 = local.y * local.y + local.x * local.x + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local);
	} else if (local.y < -half) {
		local.y += half;
		distance2 = local.y * local.y + local.x * local.x + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local);
	} else {
		distance2 = local.x * local.x + local.z * local.z;
		if (distance2 > Square(radius + HotdogRadius))
			return false;
		normal.Set(local.x, 0.0f, local.z);
	}
	normal.Normalize();
	depth = radius + HotdogRadius - sqrtf(distance2);
	position.Set(center);
	position.SubtractScaled(normal, radius - depth);
	return true;
}

// 0x005CC7B0: 8 variants. Retail keeps count in the stack slot of along2, so the frame is 4 bytes smaller; order of the sums for the position.
int phBoundHotdog::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	Vector3 start(segment->StartPos);
	Vector3 end(segment->EndPos);
	if (IsOffset) {
		start.Subtract(Offset);
		end.Subtract(Offset);
	}
	if (IsInside(start) && IsInside(end))
		return 0;
	float t1, t2, along1, along2;
	int part1, part2;
	int count = FindHits(start, end, &t1, &t2, &along1, &along2, &part1, &part2);
	if (!count)
		return 0;
	if (!in || segment->Flag == 3)
		return 1;
	Vector3 move;
	move.Subtract(segment->EndPos, segment->StartPos);
	move.Scale(t1);
	start.Add(move);
	Vector3 normal = ComputeNormal(start, part1);
	start.Set(segment->StartPos);
	start.Add(move);
	move.Subtract(start, segment->EndPos);
	in->Set(start, normal, t1, normal.Dot(move), part1, true, 0);
	if (count == 1 || !out)
		return 1;
	move.Subtract(segment->StartPos, segment->EndPos);
	move.Scale(1.0f - t2);
	end.Add(move);
	normal = ComputeNormal(end, part2);
	start.Add(move, segment->EndPos);
	out->Set(start, normal, t2, normal.Dot(move), part2, false, 0);
	return 2;
}

// 0x005CCAC0: 7 variants. One product, normal.z, is popped one instruction later.
bool phBoundHotdog::TestPoint(const Vector3 &point, phIntersection *intersection) const
{
	Vector3 local(point);
	if (IsOffset)
		local.Subtract(Offset);
	if (!IsInside(local))
		return false;
	if (intersection) {
		float half = Length * 0.5f;
		float y;
		int part;
		if (local.y < -half) {
			y = local.y + half;
			part = 0;
		} else if (local.y > half) {
			y = local.y - half;
			part = 1;
		} else {
			y = 0.0f;
			part = 2;
		}
		float distance = sqrtf(local.x * local.x + local.z * local.z + y * y);
		float scale = 1.0f / distance;
		Vector3 normal(local.x * scale, y * scale, local.z * scale);
		intersection->Set(point, normal, 0.0f, HotdogRadius - distance, part, false, 0);
	}
	return true;
}

// 0x005CCBE0: 10 variants. The variant with end reused instead of move and `start.Set(segment->StartPos); start.Add(end);` was nearest: only the order of the FPU stack in that sum.
bool phBoundHotdog::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	Vector3 start(segment->StartPos);
	Vector3 end(segment->EndPos);
	if (IsOffset) {
		start.Subtract(Offset);
		end.Subtract(Offset);
	}
	if (IsInside(start))
		return false;
	float t1, t2, along1, along2;
	int part1, part2;
	if (!FindHits(start, end, &t1, &t2, &along1, &along2, &part1, &part2) || t1 > maxDistance)
		return false;
	if (!intersection || segment->Flag == 2)
		return true;
	end.Subtract(segment->EndPos, segment->StartPos);
	end.Scale(t1);
	start.Add(end);
	Vector3 normal = ComputeNormal(start, part1);
	start.Add(segment->StartPos, end);
	end.Subtract(start, segment->EndPos);
	intersection->Set(start, normal, t1, normal.Dot(end), part1, true, 0);
	return true;
}

// 0x005CB410: 8 variants, the right size. Only the order of the terms differs, in movement.Dot3x3Transpose, end.x and the last
// Transform3x3: the same is open in phBoundSphere, phBoundBox and phBoundPolygonal::TestImpactSphere. Needs ph/impact.h and
// vector/geometry.h.
bool phBoundHotdog::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 center(matrixB.d);
	center.Subtract(matrixA.d);
	Vector3 movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, center, movement);
	movement.Dot3x3Transpose(matrixA);
	const phBound *boundB = impact->BoundB;
	if (boundB->IsOffset)
		center.Add(boundB->Offset);
	Vector3 end;
	matrixA.UnTransform3x3(center, end);
	Vector3 position(ORIGIN), normal(ORIGIN);
	Vector3 start;
	start.Subtract(end, movement);
	float radius = boundB->GetRadius();
	float depth = 0.0f;
	float length2 = movement.Mag2();
	Vector3 positionB;
	bool isHit;
	if (length2 > 1e-6f && TestHotdog(start, movement, radius, sqrtf(length2), position, normal, depth, true)) {
		isHit = true;
		movement.Normalize();
		positionB.AddScaled(position, movement, depth);
	} else if (TestSphere(end, radius, position, normal, depth)) {
		isHit = true;
		positionB.SubtractScaled(position, normal, depth);
	} else {
		isHit = false;
	}
	if (!isHit)
		return false;
	center.Set(position);
	if (IsOffset)
		center.Subtract(Offset);
	int part;
	if (normal.y > 1e-12f)
		part = 1;
	else if (normal.y < -1e-12f)
		part = 0;
	else
		part = 2;
	normal.Negate();
	matrixA.Transform(position);
	matrixA.Transform(positionB);
	matrixA.Transform3x3(normal);
	impact->AddContact(position, positionB, normal, depth, 0, part, 0);
	return true;
}

// 0x005CCDE0: 10 variants. Only position.x += Offset.x at the end differs: retail loads Offset.x first. The block around end is what puts the
// result of ComputeNormal in its slot. Needs vector/geometry.h.
bool phBoundHotdog::TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
	float &depth, bool isSweep) const
{
	Vector3 local(center);
	if (IsOffset)
		local.Subtract(Offset);
	if (!isSweep) {
		float half = Length * 0.5f;
		Vector3 start(0.0f, -half, 0.0f);
		Vector3 direction(0.0f, Length, 0.0f);
		float t1, t2;
		FUN_006114c0(local, axis, start, direction, &t1, &t2);
		position.AddScaled(local, axis, t1);
		depth = position.x * position.x + position.z * position.z;
		float reach2 = Square(radius + HotdogRadius);
		if (depth > reach2)
			return false;
		float y;
		if (t2 >= 1.0f) {
			y = half;
			depth += Square(position.y - half);
			if (depth > reach2)
				return false;
		} else if (t2 <= 0.0f) {
			y = -half;
			depth += Square(position.y + half);
			if (depth > reach2)
				return false;
		} else {
			y = t2 * Length - half;
		}
		if (depth > 1e-12f) {
			depth = sqrtf(depth);
			normal.Set(position.x, position.y - y, position.z);
			normal.InvScale(depth);
			depth = radius + HotdogRadius - depth;
			position.SubtractScaled(normal, radius - depth);
		} else {
			normal.Set(axis.z, 0.0f, -axis.x);
			depth = normal.Mag2();
			if (depth > 1e-12f)
				normal.InvScale(sqrtf(depth));
			else
				normal.Set(1.0f, 0.0f, 0.0f);
			depth = radius + HotdogRadius;
			position.SubtractScaled(normal, HotdogRadius);
		}
	} else {
		float oldRadius = HotdogRadius;
		HotdogRadius += radius;
		if (IsInside(local)) {
			HotdogRadius = oldRadius;
			return false;
		}
		float t1, t2, along1, along2;
		int part1, part2;
		int numHits;
		{
			Vector3 end;
			end.Add(local, axis);
			numHits = FindHits(local, end, &t1, &t2, &along1, &along2, &part1, &part2);
		}
		HotdogRadius = oldRadius;
		if (!numHits)
			return false;
		position.AddScaled(local, axis, t1);
		normal.Set(ComputeNormal(position, part1));
		if (normal.Dot(axis) <= 0.0f) {
			depth = (1.0f - t1) * length;
			position.SubtractScaled(normal, radius);
		} else {
			return false;
		}
	}
	if (IsOffset)
		position.Add(Offset, position);
	return true;
}

// 0x005CAE40, 10 variants, the right size and instruction count: it belongs after 0x005CAD60. Only the order of the terms in the two
// sums b = x * move.x + y * move.y + z * move.z differs (z, y, x in the first one and y, z, x in the second one in the original). For a
// vertical segment it takes root - half for the lower end, where -half - root is meant. Needs ph/swap.h.
// Our name.
inline void SwapFloats(float &a, float &b)
{
	float old = a;
	a = b;
	b = old;
}

// 0x005CAE40
int phBoundHotdog::FindHits(const Vector3 &start, const Vector3 &end, float *t1, float *t2, float *along1, float *along2, int *part1,
	int *part2) const
{
	*t1 = -1.0f;
	*t2 = -1.0f;
	*part1 = -1;
	*part2 = -1;
	float half = Length * 0.5f;
	Vector3 move(end);
	move.Subtract(start);
	float moveZ2 = move.z * move.z;
	float moveX2 = move.x * move.x;
	float flat2 = moveX2 + moveZ2;
	float y1, y2;
	if (flat2 > 1e-6f) {
		Vector3 side(-move.z, 0.0f, move.x);
		side.Normalize();
		if (fabsf(start.Dot(side)) > HotdogRadius)
			return 0;
		float b = start.x * move.x + start.z * move.z;
		float root = b * b - (start.x * start.x + start.z * start.z - Square(HotdogRadius)) * flat2;
		root = root > 0.0f ? sqrtf(root) : 0.0f;
		float inv = 1.0f / flat2;
		*t1 = (-b - root) * inv;
		*t2 = (root - b) * inv;
		y1 = start.y + move.y * *t1;
		y2 = start.y + move.y * *t2;
		float low = -half;
		if (y1 >= low && y1 <= half)
			*part1 = 2;
		bool isEndHit = true;
		if (y2 >= low && y2 <= half) {
			*part2 = 2;
			isEndHit = *part1 != 2;
		}
		if (isEndHit) {
			float move2 = move.y * move.y + moveX2 + moveZ2;
			float inv2 = 1.0f / move2;
			float x, y, z;
			if (y1 < low || y2 < low) {
				x = start.x;
				y = start.y + half;
				z = start.z;
				b = x * move.x + y * move.y + z * move.z;
				root = b * b - (x * x + y * y + z * z - HotdogRadius * HotdogRadius) * move2;
				if (root >= 0.0f) {
					root = sqrtf(root);
					if (y1 < low) {
						*part1 = 0;
						*t1 = (-b - root) * inv2;
					}
					if (y2 < low) {
						*part2 = 0;
						*t2 = (root - b) * inv2;
					}
				}
			}
			if (y1 > half || y2 > half) {
				x = start.x;
				y = start.y - half;
				z = start.z;
				b = x * move.x + y * move.y + z * move.z;
				root = b * b - (x * x + y * y + z * z - HotdogRadius * HotdogRadius) * move2;
				if (root >= 0.0f) {
					root = sqrtf(root);
					if (y1 > half) {
						*part1 = 1;
						*t1 = (-b - root) * inv2;
					}
					if (y2 > half) {
						*part2 = 1;
						*t2 = (root - b) * inv2;
					}
				}
			}
		}
	} else {
		float root = HotdogRadius * HotdogRadius - (start.x * start.x + start.z * start.z);
		if (root <= 0.0f)
			return 0;
		root = sqrtf(root);
		*part1 = 0;
		y1 = root - half;
		float inv = 1.0f / move.y;
		*t1 = (y1 - start.y) * inv;
		y2 = root + half;
		*part2 = 1;
		*t2 = (y2 - start.y) * inv;
	}
	float invLength = 1.0f / Length;
	if (*part1 >= 0 && *t1 >= 0.0f && *t1 <= 1.0f) {
		*along1 = (y1 + half) * invLength;
		if (*part2 >= 0 && *t2 >= 0.0f && *t2 <= 1.0f) {
			*along2 = (y2 + half) * invLength;
			if (*t1 > *t2) {
				SwapFloats(*t1, *t2);
				SwapFloats(*along1, *along2);
				Swap(*part1, *part2);
			}
			return 2;
		}
		return 1;
	}
	if (*part2 >= 0 && *t2 >= 0.0f && *t2 <= 1.0f) {
		*t1 = *t2;
		*along1 = (y2 + half) * invLength;
		*part1 = *part2;
		return 1;
	}
	return 0;
}

// 0x005CB7F0, 10 variants, the right size (3,056 bytes, 835 of 833 instructions; 64 lines differ): it belongs after 0x005CB390 and
// needs ph/impact.h and vector/geometry.h. Open: the order of the terms in the first two sums of the last Transform3x3, and with it two
// places with other FPU stack orders.
// 0x005CB7F0
bool phBoundHotdog::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixA = *impact->MatrixA;
	const Matrix34 &matrixB = *impact->MatrixB;
	Vector3 offset(matrixB.d);
	offset.Subtract(matrixA.d);
	Vector3 movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, offset, movement);
	float x = movement.Dot(matrixA.a);
	float y = movement.Dot(matrixA.b);
	movement.z = movement.Dot(matrixA.c);
	movement.x = x;
	movement.y = y;
	const phBoundHotdog *other = (const phBoundHotdog *)impact->BoundB;
	float radiusB = other->GetHotdogRadius();
	float lengthB = other->GetLength();
	// Both axes in the space of A, with y along the axis of A.
	Vector3 startB(0.0f, lengthB * -0.5f, 0.0f);
	if (other->IsOffset)
		startB.Add(other->Offset);
	Vector3 world;
	matrixB.Transform(startB, world);
	matrixA.UnTransform(world, startB);
	world.Scale(matrixB.b, lengthB);
	Vector3 axisB;
	matrixA.UnTransform3x3(world, axisB);
	Vector3 startA(0.0f, Length * -0.5f, 0.0f);
	if (IsOffset)
		startA.Add(Offset);
	Vector3 axisA(0.0f, Length, 0.0f);
	float t1, t2;
	FUN_006114c0(startA, axisA, startB, axisB, &t1, &t2);
	Vector3 position;
	position.AddScaled(startA, axisA, t1);
	Vector3 normal;
	normal.AddScaled(startB, axisB, t2);
	normal.Negate();
	normal.Add(position);
	float mag2 = normal.Mag2();
	float depth;
	int partA, partB;
	Vector3 positionB;
	if (mag2 > 1e-6f) {
		float distance = sqrtf(mag2);
		float reach = radiusB + HotdogRadius;
		depth = reach - distance;
		if (depth < 0.0f)
			return false;
		normal.InvScale(distance);
		if (normal.Dot(movement) < -distance) {
			normal.Negate();
			depth = reach * 2.0f - depth;
		}
		world.Cross(axisA, axisB);
		float area = lengthB * Length;
		if (!(world.Mag2() < area * area * 0.001225f) && !(t1 > 0.0f && t1 < 1.0f) && !(t2 > 0.0f && t2 < 1.0f)) {
			// Two contacts, where the cylinders begin and end to lie next to each other.
			float endA = axisA.y + startA.y;
			float endB = axisB.y + startB.y;
			float along;
			int partA2, partB2;
			if (startA.y < startB.y) {
				float inv = 1.0f / Length;
				partA = 2;
				partB = 0;
				t1 = (startB.y - startA.y) * inv;
				along = (endB - startA.y) * inv;
				if (along > 1.0f) {
					along = 1.0f;
					partA2 = 1;
					partB2 = 2;
				} else {
					partA2 = 2;
					partB2 = 1;
				}
			} else if (startA.y > endB) {
				float inv = 1.0f / Length;
				partA = 2;
				partB = 1;
				t1 = (endB - startA.y) * inv;
				along = (startB.y - startA.y) * inv;
				if (along < 0.0f) {
					along = 0.0f;
					partA2 = 1;
					partB2 = 2;
				} else {
					partA2 = 2;
					partB2 = 0;
				}
			} else {
				t1 = 0.0f;
				partA = 0;
				partB = 2;
				float t = (endA - startB.y) / lengthB;
				if (t < 0.0f) {
					partA2 = 2;
					partB2 = 0;
					along = (startB.y - startA.y) / Length;
				} else if (t > 1.0f) {
					partA2 = 2;
					partB2 = 1;
					along = (endB - startA.y) / Length;
				} else {
					along = 1.0f;
					partA2 = 1;
					partB2 = 2;
				}
			}
			world.AddScaled(startA, axisA, t1);
			matrixA.Transform(world, position);
			matrixA.Transform3x3(normal);
			position.SubtractScaled(normal, HotdogRadius);
			positionB.AddScaled(position, normal, depth);
			if (impact->AddContact(position, positionB, normal, depth, 0, partA, partB))
				return true;
			world.AddScaled(startA, axisA, along);
			depth = radiusB + HotdogRadius - DistanceLineToPoint(startB, axisB, world);
			if (depth < 0.0f)
				return true;
			matrixA.Transform(world, position);
			position.SubtractScaled(normal, HotdogRadius);
			positionB.AddScaled(position, normal, depth);
			impact->AddContact(position, positionB, normal, depth, 0, partA2, partB2);
			return true;
		}
		if (t1 <= 0.0f)
			partA = 0;
		else if (t1 >= 1.0f)
			partA = 1;
		else
			partA = 2;
		if (t2 <= 0.0f)
			partB = 0;
		else if (t2 >= 1.0f)
			partB = 1;
		else
			partB = 2;
	} else {
		// The axes meet.
		normal.Set(axisB.z, 0.0f, -axisB.x);
		if (!(t1 <= 0.0f || t1 >= 1.0f)) {
			if (t2 <= 0.0f)
				normal.Set(axisB.x, 0.0f, axisB.z);
			else if (t2 >= 1.0f)
				normal.Set(-axisB.x, 0.0f, -axisB.z);
		} else {
			normal.Cross(axisB);
		}
		mag2 = normal.Mag2();
		if (mag2 > 1e-6f) {
			normal.InvScale(sqrtf(mag2));
			if (normal.Dot(movement) < 0.0f)
				normal.Negate();
		} else {
			mag2 = movement.Mag2();
			if (mag2 > 1e-6f)
				normal.Scale(movement, 1.0f / sqrtf(mag2));
			else
				normal.Set(1.0f, 0.0f, 0.0f);
		}
		depth = radiusB + HotdogRadius;
		partA = 2;
		partB = 2;
	}
	matrixA.Transform(position);
	matrixA.Transform3x3(normal);
	positionB.SubtractScaled(position, normal, HotdogRadius - depth);
	position.SubtractScaled(normal, HotdogRadius);
	impact->AddContact(position, positionB, normal, depth, 0, partA, partB);
	return true;
}
