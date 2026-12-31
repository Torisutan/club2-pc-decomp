#ifndef PH_BOUND_H
#define PH_BOUND_H

#include "ph/config.h"
#include "vector/matrix34.h"

class datBaseTokenizer;
class phImpact;
class phMaterial;
struct datResource;

// Class names: the exe. phBound in OpenMM2, code/midtown2/ph/phbound.h (GPL-3.0), is an older version with another layout.
// The members have our names. The VirtualNN keep the functions we have not named in place.
class phBoundBase {
public:
	virtual ~phBoundBase() {}
};

class phBound : public phBoundBase {
public:
	// The names that a bound file has for its type. 0x0B, 0x0E and others exist too.
	enum { SPHERE = 0, HOTDOG = 1, BOX = 2, GEOMETRY = 3, OCTREE = 9, QUADTREE = 10, SPLINEROAD = 13, UNKNOWN14 = 14, COMPOSITE = 16 };

	virtual ~phBound();
	virtual void Virtual04();
	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual void SetCentroid(const Vector3 &centroid);
	virtual int GetNumMaterials() const;
	virtual phMaterial *GetMaterialByIndex(int index) const;	// our name
	virtual void SetMaterial(phMaterial *material);	// our name
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual void Virtual24();
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool HasPartMaterial(int part) const;
	virtual bool Virtual30();
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool Virtual3C();
	virtual void Virtual40();
	virtual void Virtual44();
	virtual bool TestSphere();
	virtual bool TestHotdog();
	virtual void Virtual50();
	virtual void Virtual54();
	virtual void Virtual58();
	virtual void Virtual5C();
	virtual void Virtual60();
	virtual void Virtual64();
	virtual void Virtual68();
	virtual void Virtual6C();
	virtual bool TestImpact(phImpact *impact) const;
	virtual void Virtual74();
	virtual void Copy(const phBound *bound);
	virtual phBound *Clone() const;
	virtual void LoadBinary_v110(datBaseTokenizer &tokenizer);	// Load_v110 in messages of the exe, for both
	virtual void LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual void Virtual88();
	virtual void Virtual8C();

	static phBound *LoadASCII(datBaseTokenizer &tokenizer);

	bool LoadBinaryData(datBaseTokenizer &tokenizer, int version);	// our name, 0x005A3FD0
	bool LoadASCIIData(datBaseTokenizer &tokenizer, int version);	// our name, 0x005A3FA0

	void AddRef() { if (phConfig::IsRefCountingEnabled()) RefCount++; }
	int Release(bool deleteThis = true);

	int GetType() const { return Type; }
	float GetRadius() const { return Radius; }
	const Vector3 &GetCentroid() const { return Centroid; }
	float GetOverhang() const { return Unknown3C; }	// our name
	void GetWorldOffset(const Matrix34 &matrix, Vector3 &offset) const;
	void GetSize(Vector3 &size) const { size.Subtract(Max, Min); }	// not inlined at 0x00473E70

	unsigned char Type;                  // +0x04
	unsigned char NumMaterials;          // +0x05
	bool IsOffset;                       // +0x06
	bool HasCentroid;                    // +0x07
	Vector3 Min;                         // +0x08
	Vector3 Max;                         // +0x14
	Vector3 Offset;                      // +0x20
	Vector3 Centroid;                    // +0x2C
	float Radius;                        // +0x38
	float Unknown3C;                     // another radius: how far it can reach out of its room
	int Unknown40;
	int Unknown44;
	unsigned short RefCount;             // +0x48
};

class phBoundHotdog : public phBound {
public:
	float GetHotdogRadius() const { return HotdogRadius; }
	float GetLength() const { return Length; }

	float HotdogRadius;                  // +0x4C
	float Length;                        // +0x50
};

class phPolygon;

// An edge that two polygons share. phPolyPair in OpenMM2, code/midtown2/ph/phpolypair.h (GPL-3.0), is an older version.
struct phPolyPair {
	phPolyPair() { Unknown00 = 0; Unknown02 = 0; }
	void operator=(const phPolyPair &pair) { Unknown00 = pair.Unknown00; Unknown02 = pair.Unknown02; }

	unsigned short Unknown00;
	unsigned short Unknown02;
};

// Four numbers from -1 to 1 in 16 bits each: the normal of an edge and the cosine of the angle between its polygons. Our names.
struct phEdgeNormal {
	void GetNormal(Vector3 &normal) const;
	float GetCosine() const { return (Cosine - 32768.0f) * (1.0f / 32768.0f); }

	union {
		unsigned __int64 Bits;
		struct {
			unsigned short X, Y, Z, Cosine;
		};
	};
};

// The octree and the quadtree start with the same members. phBoundPolygonal and phBoundGeometry are split as in OpenMM2,
// code/midtown2/ph/phboundpolygonal.h and phboundgeometry.h (GPL-3.0), which has GetEdgeCosine and GetEdgeNormal too.
class phBoundPolygonal : public phBound {
public:
	phBoundPolygonal();

	virtual void Virtual90();
	virtual float GetEdgeCosine(int edge) const = 0;
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const = 0;

	int GetNumPolygons() const { return NumPolygons; }
	const Vector3 *GetVertices() const { return Vertices; }
	const phPolygon *GetPolygons() const { return Polygons; }

	int NumVertices;                     // +0x4C
	int NumPolygons;                     // +0x50
	int NumEdges;                        // +0x54
	unsigned short Unknown58;
	int Unknown5C;
	int Unknown60;
	int Unknown64;
	int Unknown68;
	int Unknown6C;
	int Unknown70;
	Vector3 *Vertices;                   // +0x74
	phPolygon *Polygons;                 // +0x78
	phPolyPair *Edges;                   // +0x7C
};

class phBoundGeometry : public phBoundPolygonal {
public:
	phBoundGeometry();
	phBoundGeometry(datResource &resource);
	virtual ~phBoundGeometry();

	virtual int GetNumMaterials() const { return NumMaterials; }
	virtual phMaterial *GetMaterialByIndex(int index) const { return Materials[index]; }
	virtual float GetEdgeCosine(int edge) const { return EdgeNormals[edge].GetCosine(); }
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const { EdgeNormals[edge].GetNormal(normal); return normal; }

	phMaterial **Materials;              // +0x80
	int Unknown84;
	phEdgeNormal *EdgeNormals;           // +0x88
};

class phBoundComposite : public phBound {
public:
	phBoundComposite(int count);

	int GetNumBounds() const { return NumBounds; }
	phBound *GetBound(int index) const { return Bounds[index]; }
	void SetBound(int index, phBound *bound);	// our name, 0x005A5DF0

	int Unknown4C;                       // also a count
	int NumBounds;                       // +0x50
	phBound **Bounds;                    // +0x54
	int Unknown58;
	int Unknown5C;
	Matrix34 *Matrices;                  // +0x60, our name, as is LastMatrices
	Matrix34 *LastMatrices;              // +0x64
	int Unknown68;
};

// 0x0059E560, in boundloader.cpp. The name is ours.
phBound *LoadBound(const char *name);

#endif
