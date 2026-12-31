// The class names phBoundOctree and phBoundQuadtree are from messages of the exe. phBoundTree and the member names are ours.
#ifndef PH_BOUNDOCTREE_H
#define PH_BOUNDOCTREE_H

#include "ph/bound.h"

// A mesh whose polygons are sorted into a tree.
class phBoundTree : public phBoundGeometry {
public:
	phBoundTree();                                       // 0x005CD1D0
	phBoundTree(datResource &resource);                  // 0x005CD200
	virtual ~phBoundTree();                              // 0x005CD1F0
};

class phOctreeCell;

class phBoundOctree : public phBoundTree {
public:
	phBoundOctree();                                     // 0x005C0C00
	phBoundOctree(datResource &resource);                // 0x005C3360
	virtual ~phBoundOctree();                            // 0x005C33B0

	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;	// 0x005C3310
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;	// 0x005C2740
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005C2790
	virtual bool TestSegments(phSegmentGroup &group) const;	// 0x005C3340
	virtual bool TestImpactSphere(phImpact *impact);	// 0x005C2ED0
	virtual bool TestImpactHotdog(phImpact *impact);	// 0x005C2FE0
	virtual bool TestImpactGeometry(phImpact *impact);	// 0x005C33E0
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);	// 0x005C0C20
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);	// 0x005C22F0
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);	// 0x005C0C40
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);	// 0x005C23E0

	phOctreeCell *Root;                  // +0x8C
};

class phQuadtreeCell;

class phBoundQuadtree : public phBoundTree {
public:
	phBoundQuadtree();                                   // 0x005BE030
	phBoundQuadtree(datResource &resource);              // 0x005C06B0
	virtual ~phBoundQuadtree();                          // 0x005C06A0

	virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;	// 0x005C0AB0
	virtual bool TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const;	// 0x005BFF20
	virtual bool TestHotdog(const Vector3 &center, const Vector3 &axis, float radius, float length, Vector3 &position, Vector3 &normal,
		float &depth, bool isSweep) const;                   // 0x005BFF70
	virtual bool TestSegments(phSegmentGroup &group) const;	// 0x005C0AE0
	virtual bool TestImpactSphere(phImpact *impact);	// 0x005C0700
	virtual bool TestImpactHotdog(phImpact *impact);	// 0x005C0810
	virtual bool TestImpactGeometry(phImpact *impact);	// 0x005C0B30
	virtual bool LoadBinary_v110(datBaseTokenizer &tokenizer);	// 0x005BE050
	virtual bool LoadASCII_v110(datBaseTokenizer &tokenizer);	// 0x005BF800
	virtual bool SaveBinary_v110(datBaseTokenizer &tokenizer);	// 0x005BE070
	virtual bool SaveASCII_v110(datBaseTokenizer &tokenizer);	// 0x005BF970

	phQuadtreeCell *Root;                // +0x8C
};

#endif
