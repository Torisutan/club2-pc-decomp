// The file name is mcshadow.cpp. The names are ours. Only what other files use is declared.
#ifndef MCEFFECTS_MCSHADOW_H
#define MCEFFECTS_MCSHADOW_H

#include "vector/matrix34.h"

class crSkeleton;

// The shadow of a car and of who rides on it.
class mcCarShadow {
public:
	int Unknown00;
	const crSkeleton *Rider;                             // +0x04
	int Unknown08[3];
};

// The shape of a model without its textures: finds the edges that form its outline from where the camera is.
class mcShadowModel {
public:
	mcShadowModel();                                     // 0x0050B9C0
	~mcShadowModel();                                    // 0x0050C370, calls Free

	// skinned: with room for the vertices of a model with bones, a guess.
	void Load(const char *name, bool skinned);           // 0x0050C380
	void Free();                                         // 0x0050B9E0
	void FindOutline(const Vector3 &position);           // 0x0050BB30, as seen from there
	void DrawOutline();                                  // 0x0050BA50, with the current color
	void SetMatrix(const Matrix34 &matrix) { Matrix.Set(matrix); }	// not inlined at 0x00491E60

	struct Triangle {
		int Vertices[3];
		Vector3 Normal;                                  // +0x0C
		int FacesCamera;                                 // +0x18, 0 or 1
	};
	struct Edge {
		int Triangles[2];
		int Vertices[2];                                 // +0x08
		int Unknown10[2];
		bool IsOutline;                                  // +0x18, one of the triangles faces the camera, the other one does not
	};

	int NumVertices;                                     // +0x00
	Vector3 *Vertices;                                   // +0x04
	void *Unknown08;                                     // +0x08, 100 bytes for each vertex, if skinned
	int NumTriangles;                                    // +0x0C
	Triangle *Triangles;                                 // +0x10
	int NumEdges;                                        // +0x14
	Edge *Edges;                                         // +0x18
	int NumOutlineEdges;                                 // +0x1C
	int NumFrontTriangles;                               // +0x20
	Matrix34 Matrix;                                     // +0x24
};

#endif
