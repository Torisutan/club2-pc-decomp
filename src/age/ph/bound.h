#ifndef PH_BOUND_H
#define PH_BOUND_H

#include "ph/config.h"
#include "vector/matrix34.h"

class datBaseTokenizer;
class phImpact;
class phIntersection;
class phMaterial;
class phSegment;
class phSegmentGroup;
struct datResource;

// Class names: the exe. phBound in OpenMM2, code/midtown2/ph/phbound.h (GPL-3.0), is an older version with another layout.
// The members have our names. The VirtualNN keep the functions we have not named in place.
class phBoundBase {
public:
	phBoundBase() {}
	virtual ~phBoundBase();
};

class phBound : public phBoundBase {
public:
	// The names that a bound file has for its type. TERRAIN to TERRAINOCTREE8 and those with a number are ours.
	enum { SPHERE = 0, HOTDOG = 1, BOX = 2, GEOMETRY = 3, UNKNOWN4 = 4, TERRAIN = 5, TERRAIN6 = 6, TERRAINOCTREE = 7,
		TERRAINOCTREE8 = 8, OCTREE = 9, QUADTREE = 10, OTGRID = 11, UNKNOWN12 = 12, SPLINEROAD = 13, FORCESPHERE = 14, UNKNOWN19 = 19,
		COMPOSITE = 16, HOLDER = 17, NONE = 255 };

	phBound();
	phBound(datResource &resource);
	virtual ~phBound();

	virtual void Reset() {}	// our name
	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual void SetCentroid(const Vector3 &centroid);
	virtual int GetNumMaterials() const { return NumMaterials; }	// not inlined at 0x0056C930
	virtual phMaterial *GetMaterialByIndex(int index) const = 0;	// our name
	virtual void SetMaterial(phMaterial *material) {}	// our name
	virtual phMaterial *GetMaterial(int index, int part) const { return 0; }
	virtual int GetMaterialIndex(int index, int part) const { return 0; }	// our name
	virtual phMaterial *GetPartMaterial(int part) const { return 0; }	// not inlined at 0x005A3E30
	virtual bool IsPolygonal(int part) const { return false; }	// our name
	virtual bool IsForceField() const { return false; }	// our name
	virtual float GetVolume() const { return 1.0f; }
	virtual Vector3 ComputeAngInertia(float mass) const { return Vector3(1.0f, 1.0f, 1.0f); }	// not inlined at 0x005A2250
	// The tests of a bound work in its own space. All names from here to GetExtent are ours, except TestSphere and TestHotdog.
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const { return false; }
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const = 0;
	// Returns how many there are: where the segment goes in, and where it goes out.
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const = 0;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestSegments(phSegmentGroup &group) const;
	// These test the bound of B in the impact, which has the type in the name. The bound itself is that of A.
	virtual bool TestImpactSphere(phImpact *impact) { return false; }
	virtual bool TestImpactHotdog(phImpact *impact) { return false; }
	virtual bool Virtual5C(phImpact *impact) { return false; }
	virtual bool TestImpactBox(phImpact *impact) { return false; }
	virtual bool TestImpactGeometry(phImpact *impact) { return false; }
	virtual bool TestImpactUnknown4(phImpact *impact) { return false; }
	virtual bool Virtual6C(phImpact *impact) { return false; }
	virtual bool TestImpact(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const { return Unknown3C; }	// not inlined at 0x005A2270
	virtual void Copy(const phBound *bound);
	virtual phBound *Clone() const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);	// Load_v110 in messages of the exe, for both
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);	// and Save_v110
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();

	static phBound *Create(int type);	// our name, 0x0059D7E0, in boundloader.cpp
	static phBound *LoadASCII(datBaseTokenizer &tokenizer);
	static bool SaveASCII(datBaseTokenizer &tokenizer, phBound *bound, int version);	// our name, 0x0059DDE0
	// Calls the constructor for the bound at this offset in a loaded resource. 0x0059DE80, our name.
	static void PlaceBound(datResource &resource, int offset);

	bool LoadBinaryData(datBaseTokenizer &tokenizer, int version);	// our name, as is the next
	bool LoadASCIIData(datBaseTokenizer &tokenizer, int version);
	bool SaveASCIIData(datBaseTokenizer &tokenizer, int version);
	void CalculateSpheres();	// our name: Offset and the radii from Min and Max
	void UpdateTolerance();	// our name

	void AddRef() { if (phConfig::IsRefCountingEnabled()) RefCount++; }
	int Release(bool deleteThis = true);

	int GetType() const { return Type; }
	float GetRadius() const { return Radius; }
	const Vector3 &GetCentroid() const { return Centroid; }
	float GetOverhang() const { return Unknown3C; }	// our name
	void GetWorldOffset(const Matrix34 &matrix, Vector3 &offset) const;
	Vector3 GetWorldOffset(const Matrix34 &matrix) const;
	void GetWorldCentroid(const Matrix34 &matrix, Vector3 &centroid) const;	// our name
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
	float Tolerance;                     // +0x40, our name: impacts of the bound begin at this distance
	float ContactTolerance;              // +0x44, our name
	unsigned short RefCount;             // +0x48
};

class phBoundHotdog : public phBound {
public:
	phBoundHotdog();                                     // 0x005CC730
	phBoundHotdog(datResource &resource);                // 0x005CA980
	virtual ~phBoundHotdog();

	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const;
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();

	float GetHotdogRadius() const { return HotdogRadius; }
	float GetLength() const { return Length; }

	float HotdogRadius;                  // +0x4C
	float Length;                        // +0x50
	phMaterial *Material;                // +0x54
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
	phBoundPolygonal();                                  // 0x005B3D10
	phBoundPolygonal(datResource &resource);             // 0x005B75C0

	virtual bool IsPolygonal(int part) const { return true; }
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;
	virtual bool TestImpactSphere(phImpact *impact);
	virtual bool TestImpactHotdog(phImpact *impact);
	virtual bool TestImpactBox(phImpact *impact) { return TestImpactGeometry(impact); }	// not inlined at 0x005C5520
	virtual bool TestImpactGeometry(phImpact *impact);
	virtual float GetExtent(const Vector3 &direction) const;
	virtual void Copy(const phBound *bound);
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

	virtual void SetOffset(const Vector3 &offset);
	virtual void ShiftOffset(const Vector3 &offset);
	virtual phMaterial *GetMaterialByIndex(int index) const { return Materials[index]; }
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual int GetMaterialIndex(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool TestImpactBox(phImpact *impact);
	virtual void Copy(const phBound *bound);
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual float GetEdgeCosine(int edge) const { return EdgeNormals[edge].GetCosine(); }
	virtual const Vector3 &GetEdgeNormal(int edge, Vector3 &normal) const { EdgeNormals[edge].GetNormal(normal); return normal; }

	// Files from before version 1.10. Our names.
	bool LoadOldBinary(const char *name, int options);	// 0x005B2D60
	bool LoadOldASCII(const char *name, int options);	// 0x005B3B40

	phMaterial **Materials;              // +0x80
	int Unknown84;
	phEdgeNormal *EdgeNormals;           // +0x88
};

// Several bounds that move together. The first 12 virtual functions that have a part give it to that bound.
class phBoundComposite : public phBound {
public:
	phBoundComposite(int count);
	phBoundComposite(datResource &resource);
	virtual ~phBoundComposite();

	virtual int GetNumMaterials() const;
	virtual phMaterial *GetMaterialByIndex(int index) const;
	virtual void SetMaterial(phMaterial *material);
	virtual phMaterial *GetMaterial(int index, int part) const;
	virtual int GetMaterialIndex(int index, int part) const;
	virtual phMaterial *GetPartMaterial(int part) const;
	virtual bool IsPolygonal(int part) const;
	virtual float GetVolume() const;
	virtual Vector3 ComputeAngInertia(float mass) const;
	virtual bool TestPoint(const Vector3 &point, phIntersection *intersection) const;
	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
	virtual int FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const;	// 0x005A77F0
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;	// 0x005A6930
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005A6BA0
	virtual bool TestImpactSphere(phImpact *impact) { return TestImpact(impact); }	// not inlined at 0x005A7440
	virtual bool TestImpactHotdog(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactBox(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactGeometry(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpactUnknown4(phImpact *impact) { return TestImpact(impact); }
	virtual bool TestImpact(phImpact *impact);           // 0x005A6F80
	virtual void Copy(const phBound *bound);
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);
	virtual void CalculateExtents();
	virtual phMaterial *GetMaterialByIndex(int index, int part) const;

	void Create(int count);
	int GetNumBounds() const { return NumBounds; }
	phBound *GetBound(int index) const { return Bounds[index]; }
	void SetBound(int index, phBound *bound);
	void CalculateOffset();	// the average of the offsets of the parts
	void FUN_005a5e40();
	float ComputeRadius(const Matrix34 *matrices) const;
	void Update();

	int MaxBounds;                       // +0x4C
	int NumBounds;                       // +0x50
	phBound **Bounds;                    // +0x54
	phBound *WholeBound;                 // +0x58, our name: used for impacts in place of the parts if it is set
	Matrix34 *FirstMatrices;             // +0x5C, our name, as are the next two: at first all three are the same array
	Matrix34 *Matrices;                  // +0x60
	Matrix34 *LastMatrices;              // +0x64
	mutable int ActiveBound;             // +0x68, our name: the one that GetMaterialByIndex and GetNumMaterials ask
};

// 0x0059E560, in boundloader.cpp. The name is ours.
phBound *LoadBound(const char *name);

#endif
