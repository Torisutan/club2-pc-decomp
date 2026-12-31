// Not exact yet, from src/age/ph/boundhotdog.cpp.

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
