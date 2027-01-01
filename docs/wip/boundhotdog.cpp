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
