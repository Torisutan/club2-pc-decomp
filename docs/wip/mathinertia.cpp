// Not exact yet, from src/age/ph/mathinertia.cpp.

// 0x005D00A0: only the last line differs, retail keeps needed in memory and stores all three sums at the end. 10 variants.
void ComputeAngAcceleration(Vector3 &acceleration, float time, float invSeconds, const Quaternion &orient, const Vector3 &angVelocity,
	const Quaternion &goal)
{
	Quaternion turn;
	turn.Conjugate(orient);
	turn.Multiply(goal);
	Vector3 axis(turn.x, turn.y, turn.z);
	Vector3 direction;
	orient.Transform(axis, direction);
	direction.Normalize();
	float speed = angVelocity.Dot(direction);
	Vector3 side;
	side.SubtractScaled(angVelocity, direction, speed);
	side.Normalize();
	float sideAcceleration = -(side.Dot(angVelocity) * invSeconds);
	float needed = ComputeAcceleration(time, 0.0f, speed, turn.GetAngle(), 0.0f);
	acceleration.Set(direction * needed + side * sideAcceleration);
}

// An axis of a symmetric matrix that belongs to this eigenvalue.
// 0x005D0240: retail reloads y and z from memory for the length and the result, here they stay on the FPU stack. 9 variants.
Vector3 FUN_005d0240(const Vector3 &diagonal, float value, float xy, float xz, float yz)
{
	float invZ = 1.0f / (value - diagonal.z);
	float invY = 1.0f / (value - diagonal.y - invZ * yz * yz);
	float y = (invZ * xz * yz + xy) * invY;
	float z = (y * yz + xz) * invZ;
	float scale = 1.0f / sqrtf(z * z + y * y + 1.0f);
	return Vector3(scale, y * scale, z * scale);
}

// 1 / sqrt(3): every unit vector has at least one coordinate of this size.
#define AXIS_LIMIT 0.57735026919f

// 0x005D0920: 10 variants, compiled together with FUN_005d0240 above, whose registers it knows. Every instruction agrees except the size of
// the frame: retail has room for two results of FUN_005d0240 (the ones of case 2 and case 3 share theirs), here there are three.
void FUN_005d0920(float x, float y, float z, float xy, float xz, float yz, Vector3 &angInertia, Matrix34 &matrix, Matrix34 *turn)
{
	// The solutions take the place of the arguments: y, z and x are the first, the second and the third.
	switch (FUN_005cecd0(-x - y - z, (y + z) * x + y * z - xy * xy - xz * xz - yz * yz,
		z * xy * xy + y * xz * xz + x * yz * yz - 2.0f * xy * xz * yz - x * y * z, &y, &z, &x, 0.001f)) {
	case 0:
	case 1:
		angInertia.Set(y, y, y);
		turn->Identity();
		return;

	case 2: {
		turn->a.Set(FUN_005d0240(angInertia, y, xy, xz, yz));
		if (turn->a.x >= AXIS_LIMIT) {
			angInertia.Set(y, z, z);
			turn->b.Set(-turn->a.y, turn->a.x, 0.0f);
			turn->b.Normalize();
			turn->c.Cross(turn->a, turn->b);
		} else {
			if (turn->a.y < 0.0f)
				turn->a.Negate();
			if (turn->a.y >= AXIS_LIMIT) {
				turn->b.Set(turn->a);
				angInertia.Set(z, y, z);
				turn->a.Set(turn->b.y, -turn->b.x, 0.0f);
				turn->a.Normalize();
				turn->c.Cross(turn->a, turn->b);
			} else {
				turn->c.Set(turn->a);
				angInertia.Set(z, z, y);
				if (turn->c.z < 0.0f)
					turn->c.Negate();
				turn->a.Set(turn->c.z, 0.0f, -turn->c.x);
				turn->a.Normalize();
				turn->b.Cross(turn->c, turn->a);
			}
		}
		break;
	}

	case 3: {
		turn->a.Set(FUN_005d0240(angInertia, y, xy, xz, yz));
		turn->b.Set(FUN_005d0240(angInertia, z, xy, xz, yz));
		float dot = turn->b.Dot(turn->a);
		if (dot != 0.0f) {
			turn->b.SubtractScaled(turn->a, dot);
			turn->b.Normalize();
		}
		if (turn->a.x >= AXIS_LIMIT) {
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->b.y >= AXIS_LIMIT) {
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(y, z, x);
			} else {
				turn->c.Set(turn->b);
				if (turn->c.z < 0.0f)
					turn->c.Negate();
				turn->b.Cross(turn->c, turn->a);
				angInertia.Set(y, x, z);
			}
		} else if (turn->b.x >= AXIS_LIMIT) {
			turn->c.Set(turn->a);
			turn->a.Set(turn->b);
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->c.z >= AXIS_LIMIT) {
				turn->b.Cross(turn->c, turn->a);
				angInertia.Set(z, x, y);
			} else {
				turn->b.Set(turn->c);
				if (turn->b.y < 0.0f)
					turn->b.Negate();
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(z, y, x);
			}
		} else if (fabsf(turn->a.y) >= AXIS_LIMIT) {
			turn->c.Set(turn->b);
			turn->b.Set(turn->a);
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->c.z >= AXIS_LIMIT) {
				turn->a.Cross(turn->b, turn->c);
				angInertia.Set(x, y, z);
			} else {
				turn->a.Set(turn->c);
				if (turn->a.x < 0.0f)
					turn->a.Negate();
				turn->c.Cross(turn->a, turn->b);
				angInertia.Set(z, y, x);
			}
		} else {
			turn->c.Set(turn->a);
			if (turn->c.z < 0.0f)
				turn->c.Negate();
			if (turn->b.y < 0.0f)
				turn->b.Negate();
			if (turn->b.y > AXIS_LIMIT) {
				turn->a.Cross(turn->b, turn->c);
				angInertia.Set(x, z, y);
			}
		}
		break;
	}
	}

	turn->d.Zero();
	Matrix34 axes(*turn);
	axes.Dot3x3(matrix);
	matrix.Set3x3(axes);
	matrix.a.Normalize();
	matrix.b.Normalize();
	matrix.c.Normalize();
}

// The mass moments of the pyramid from a triangle to the origin, for a height of 1.
// 0x005D0640: 10 variants. The size is right, only the first part differs: retail stores edge.z without keeping it on the x87 stack.
void FUN_005d0640(Vector3 *vertices, float *x, float *y, float *z, float *xy, float *xz, float *yz)
{
	FUN_005d05b0(vertices, 0);
	Vector3 edge, side, foot;
	edge.Subtract(vertices[1], vertices[0]);
	float length2 = edge.Mag2();
	side.Subtract(vertices[2], vertices[0]);
	foot.Set(vertices[0]);
	float t = edge.Dot(side) / length2;
	foot.AddScaled(edge, t);
	Vector3 height;
	height.Subtract(vertices[2], foot);

	float x0 = vertices[0].x;
	float x1 = vertices[1].x;
	float x2 = vertices[2].x;
	float y0 = vertices[0].y;
	float y1 = vertices[1].y;
	float y2 = vertices[2].y;
	float z0 = vertices[0].z;
	float z1 = vertices[1].z;
	float z2 = vertices[2].z;
	float scale = height.Mag() * sqrtf(length2) * (1.0f / 60.0f);
	float xx = (x0 * (x0 + x1 + x2) + x2 * (x1 + x2) + x1 * x1) * scale;
	float yy = (y0 * (y0 + y1 + y2) + y2 * (y1 + y2) + y1 * y1) * scale;
	float zz = (z0 * (z0 + z1 + z2) + z2 * (z1 + z2) + z1 * z1) * scale;
	*x = yy + zz;
	*y = xx + zz;
	*z = xx + yy;
	scale *= -0.5f;
	*xy = (2.0f * (x0 * y0 + x1 * y1 + x2 * y2) + x0 * y1 + x0 * y2 + x1 * y0 + x2 * y0 + x1 * y2 + x2 * y1) * scale;
	*xz = (2.0f * (x0 * z0 + x1 * z1 + x2 * z2) + x0 * z1 + x0 * z2 + x1 * z0 + x2 * z0 + x1 * z2 + x2 * z1) * scale;
	*yz = (2.0f * (y0 * z0 + y1 * z1 + y2 * z2) + y0 * z1 + y0 * z2 + y1 * z0 + y2 * z0 + y1 * z2 + y2 * z1) * scale;
}

// 0x005D1410: 10 variants, 10 of 351 instructions differ: Area * height is loaded in the other order, one "mov cx, Vertices[3]" and the last
// store of angInertia.Set stand elsewhere. The fourth corner is never used, but the frame has room for it.
void ComputePolyhedron(float density, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	float &mass, Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix)
{
	float volume = 0.0f;
	float x = 0.0f;
	float y = 0.0f;
	float z = 0.0f;
	float xy = 0.0f;
	float xz = 0.0f;
	float yz = 0.0f;
	float scale = density * WATER_DENSITY;
	for (int i = 0; i < numPolygons; i++) {
		const phPolygon &polygon = polygons[i];
		Vector3 normal(polygon.Normal);
		Vector3 corners[4];
		float partX, partY, partZ, partXY, partXZ, partYZ;
		corners[0].Subtract(vertices[polygon.Vertices[0]], center);
		corners[1].Subtract(vertices[polygon.Vertices[1]], center);
		corners[2].Subtract(vertices[polygon.Vertices[2]], center);
		float height = corners[0].Dot(normal);
		volume += polygon.Area * height;
		FUN_005d0640(corners, &partX, &partY, &partZ, &partXY, &partXZ, &partYZ);
		x += partX * height;
		y += partY * height;
		z += partZ * height;
		xy += partXY * height;
		xz += partXZ * height;
		yz += partYZ * height;
		if (polygon.Vertices[3]) {
			corners[0].Subtract(vertices[polygon.Vertices[0]], center);
			corners[1].Subtract(vertices[polygon.Vertices[2]], center);
			corners[2].Subtract(vertices[polygon.Vertices[3]], center);
			FUN_005d0640(corners, &partX, &partY, &partZ, &partXY, &partXZ, &partYZ);
			x += partX * height;
			y += partY * height;
			z += partZ * height;
			xy += partXY * height;
			xz += partXZ * height;
			yz += partYZ * height;
		}
	}

	x = fabsf(x) * scale;
	y = fabsf(y) * scale;
	z = fabsf(z) * scale;
	mass = fabsf(volume) * scale * (1.0f / 3.0f);
	angInertia.Set(x, y, z);
	if (turn) {
		xy = scale * xy;
		xz = scale * xz;
		yz = scale * yz;
		float smallest = x < y ? (z < x ? z : x) : (z < y ? z : y);
		float largest = xy > xz ? (yz > xy ? yz : xy) : (yz > xz ? yz : xz);
		if (smallest < largest * 0.05f)
			FUN_005d0920(x, y, z, xy, xz, yz, angInertia, *matrix, turn);
	}
}
