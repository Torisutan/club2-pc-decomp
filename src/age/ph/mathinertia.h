// Mass and angular inertia of simple shapes. The file and the names are ours; the functions are at 0x005D02D0 to 0x005D189F.
#ifndef PH_MATHINERTIA_H
#define PH_MATHINERTIA_H

class Matrix34;
class Vector3;
class phPolygon;

void LimitAngInertia(Vector3 &angInertia);	// no axis below 1/20 of the largest

float ComputeSphereMass(float density, float radius);
void ComputeSphereAngInertia(float mass, float radius, Vector3 &angInertia);
void ComputeSphere(float density, float radius, float &mass, Vector3 &angInertia);
float ComputeHotdogMass(float density, float radius, float length);
void ComputeHotdogAngInertia(float mass, float radius, float length, Vector3 &angInertia);
void ComputeHotdog(float density, float radius, float length, float &mass, Vector3 &angInertia);
float ComputeBoxMass(float density, float x, float y, float z);
void ComputeBoxAngInertia(float mass, float x, float y, float z, Vector3 &angInertia);
void ComputeBox(float density, float x, float y, float z, float &mass, Vector3 &angInertia);
void ComputePolyhedron(float density, const Vector3 *vertices, const phPolygon *polygons, int numPolygons, const Vector3 &center,
	float &mass, Vector3 &angInertia, Vector3 *offset, Matrix34 *axes);

#endif
