#include "ph/mathinertia.h"
#include "vector/geometry.h"
#include "vector/matrix34.h"

// Densities are relative to water, 1000 kg for a cubic meter.
#define WATER_DENSITY 1000.0f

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
