#include "ph/mathinertia.h"
#include "ph/phmath.h"
#include "ph/polygon.h"
#include "vector/geometry.h"
#include "vector/matrix34.h"
#include "vector/quaternion.h"

// Densities are relative to water, 1000 kg for a cubic meter.
#define WATER_DENSITY 1000.0f

// 0x005D0010
float ComputeAcceleration(float time, float value, float velocity, float goal, float goalVelocity)
{
	float sum = velocity + goalVelocity;
	if (sum != 0.0f) {
		float distance = goal - value;
		float needed = 2.0f * (distance / sum);
		if (needed > 0.0f && needed < time) {
			float energy = 0.5f * (goalVelocity * goalVelocity - velocity * velocity);
			return energy / distance;
		}
	}
	float half = time * 0.5f;
	return 2.0f * (goal - value - half * velocity) / (half * half);
}

// 0x005D00A0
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
	Vector3 result(side * sideAcceleration);
	result.AddScaled(direction, needed);
	acceleration.Set(result);
}

// 0x005D02D0
void LimitAngInertia(Vector3 &angInertia)
{
	int largest = FUN_0060fad0(angInertia.x, angInertia.y, angInertia.z);
	if (largest != 0 && angInertia.x * 20.0f < angInertia[largest])
		angInertia.x = angInertia[largest] * 0.05f;
	if (largest != 1 && angInertia.y * 20.0f < angInertia[largest])
		angInertia.y = angInertia[largest] * 0.05f;
	if (largest != 2 && angInertia.z * 20.0f < angInertia[largest])
		angInertia.z = angInertia[largest] * 0.05f;
}

// 0x005D0360
float ComputeSphereMass(float density, float radius)
{
	return density * radius * radius * radius * 4188.78f;
}

// 0x005D0380
void ComputeSphereAngInertia(float mass, float radius, Vector3 &angInertia)
{
	angInertia.x = angInertia.y = angInertia.z = 0.4f * mass * radius * radius;
}

// 0x005D03B0
void ComputeSphere(float density, float radius, float &mass, Vector3 &angInertia)
{
	mass = ComputeSphereMass(density, radius);
	ComputeSphereAngInertia(mass, radius, angInertia);
}

// 0x005D03E0
float ComputeHotdogMass(float density, float radius, float length)
{
	return (1.3333333f * radius + length) * density * radius * radius * (PI * WATER_DENSITY);
}

// 0x005D0410
void ComputeHotdogAngInertia(float mass, float radius, float length, Vector3 &angInertia)
{
	float invLength = 1.0f / (4.0f / 3.0f * radius + length);
	float radius2 = radius * radius;
	float side = ((0.25f * length + radius) * (length * length) + (1.6f * radius + 2.25f * length) * radius2) * invLength * mass * (1.0f / 3.0f);
	angInertia.x = side;
	angInertia.y = (16.0f / 15.0f * radius + length) * radius2 * invLength * mass * 0.5f;
	angInertia.z = side;
}

// 0x005D04B0
void ComputeHotdog(float density, float radius, float length, float &mass, Vector3 &angInertia)
{
	mass = ComputeHotdogMass(density, radius, length);
	ComputeHotdogAngInertia(mass, radius, length, angInertia);
}

// 0x005D04F0
float ComputeBoxMass(float density, float x, float y, float z)
{
	return density * x * y * z * WATER_DENSITY;
}

// 0x005D0510
void ComputeBoxAngInertia(float mass, float x, float y, float z, Vector3 &angInertia)
{
	float y2 = y * y;
	float z2 = z * z;
	angInertia.x = (y2 + z2) * mass * (1.0f / 12.0f);
	float x2 = x * x;
	angInertia.y = (x2 + z2) * mass * (1.0f / 12.0f);
	angInertia.z = (x2 + y2) * mass * (1.0f / 12.0f);
}

// 0x005D0570
void ComputeBox(float density, float x, float y, float z, float &mass, Vector3 &angInertia)
{
	mass = ComputeBoxMass(density, x, y, z);
	ComputeBoxAngInertia(mass, x, y, z, angInertia);
}

// Turns a triangle so that its first two corners do not have an angle above 90 degrees.
// 0x005D05B0
void FUN_005d05b0(Vector3 *vertices, float *values)
{
	while (!FUN_005ceae0(vertices)) {
		Vector3 vertex(vertices[0]);
		vertices[0].Set(vertices[1]);
		vertices[1].Set(vertices[2]);
		vertices[2].Set(vertex);
		if (values) {
			float value = values[0];
			values[0] = values[1];
			values[1] = values[2];
			values[2] = value;
		}
	}
}

// The matrix of the new axes is made from the inertia of the part and not from the sum, which looks like a mistake of the original.
// 0x005D1070
void AddInertia(float mass, const Vector3 &angInertia, const Matrix34 &matrix, Matrix34 &totalMatrix, float &totalMass,
	Vector3 &totalAngInertia, Matrix34 *inverse)
{
	float newMass = mass + totalMass;
	if (newMass == 0.0f) {
		totalMass = 0.0f;
		totalAngInertia.Zero();
		if (inverse)
			inverse->Identity();
		return;
	}

	Vector3 offset(matrix.d);
	float oldMass = totalMass;
	if (oldMass > 0.0f)
		offset.Subtract(totalMatrix.d);
	Vector3 shift;
	shift.Scale(offset, mass / newMass);
	if (oldMass > 0.0f)
		totalMatrix.d.Add(shift);
	else
		totalMatrix.d.Set(shift);
	offset.Subtract(shift);

	Matrix34 inertia;
	inertia.Transpose(matrix);
	Matrix34 diagonal;
	diagonal.a.Set(angInertia.x, 0.0f, 0.0f);
	diagonal.b.Set(0.0f, angInertia.y, 0.0f);
	diagonal.c.Set(0.0f, 0.0f, angInertia.z);
	inertia.Dot3x3(diagonal);
	inertia.Dot3x3(matrix);

	totalMass = newMass;
	totalAngInertia.Add(angInertia);
	totalAngInertia.x += (offset.y * offset.y + offset.z * offset.z) * mass + (shift.y * shift.y + shift.z * shift.z) * oldMass;
	totalAngInertia.y += (offset.x * offset.x + offset.z * offset.z) * mass + (shift.x * shift.x + shift.z * shift.z) * oldMass;
	totalAngInertia.z += (offset.x * offset.x + offset.y * offset.y) * mass + (shift.x * shift.x + shift.y * shift.y) * oldMass;
	float xy = inertia.a.y - offset.x * offset.y * mass - shift.x * shift.y * oldMass;
	float xz = inertia.a.z - offset.x * offset.z * mass - shift.x * shift.z * oldMass;
	float yz = inertia.b.z - offset.y * offset.z * mass - shift.y * shift.z * oldMass;
	if (xy == 0.0f && xz == 0.0f && yz == 0.0f) {
		if (oldMass <= 0.0f)
			totalMatrix.Identity3x3();
		if (inverse) {
			inverse->Identity3x3();
			inverse->d.Negate(shift);
		}
	} else if (inverse) {
		FUN_005d0920(angInertia.x, angInertia.y, angInertia.z, xy, xz, yz, totalAngInertia, totalMatrix, inverse);
	}
}

// 0x005D1840
void ComputePolyhedronAngInertia(float mass, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	Vector3 &angInertia, Matrix34 *turn, Matrix34 *matrix)
{
	float unitMass;
	ComputePolyhedron(1.0f, vertices, polygons, numPolygons, center, unitMass, angInertia, turn, matrix);
	angInertia.Scale(mass / unitMass);
}
