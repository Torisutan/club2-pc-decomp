#ifndef PH_POLYGON_H
#define PH_POLYGON_H

#include "vector/vector3.h"

class phIntersection;
class phSegment;

// phPolygon and its methods are in OpenMM2, code/midtown2/ph/phpolygon.h (GPL-3.0). The polygon there keeps its edge normals,
// this one is packed into 32 bytes.
class phPolygon {
public:
	phPolygon();

	void Copy(const phPolygon &polygon);	// our name
	void InitTriangle(unsigned short v0, unsigned short v1, unsigned short v2, const Vector3 *vertices);
	void InitQuad(unsigned short v0, unsigned short v1, unsigned short v2, unsigned short v3, const Vector3 *vertices);
	void CalculateNormal(const Vector3 *vertices);

	int TestSegmentDirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance) const;
	int TestSegmentUndirected(const Vector3 *vertices, const phSegment &segment, phIntersection *intersection, float maxDistance,
		float minDistance) const;
	int DetectSegmentDirected(const Vector3 *vertices, const Vector3 &start, const Vector3 &end) const;

	bool IsQuad() const { return Vertices[3] != 0; }
	int GetNumVertices() const { return Vertices[3] ? 4 : 3; }

	static bool IsLoading;               // our name

	Vector3 Normal;                      // +0x00
	union {
		float Area;                      // +0x0C
		unsigned char Material;          // in the lowest byte of the area
	};
	unsigned short Vertices[4];          // +0x10, the last one is 0 in a triangle
	unsigned short Neighbors[4];         // +0x18, the polygon at each edge
};

#endif
