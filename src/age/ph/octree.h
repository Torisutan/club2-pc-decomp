// The memory that all octrees and quadtrees share while bounds are loaded. The file names octreecell.cpp and quadtreecell.cpp are in
// the exe, the names are ours. Only what other files use is declared.
#ifndef PH_OCTREE_H
#define PH_OCTREE_H

class phOctreeCell {
public:
	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);	// 0x0059E670
	static void FreeBuffers();                           // 0x0059E770
};

class phQuadtreeCell {
public:
	static void CreateBuffers(int maxPolys, int maxEdges, int maxVerts);	// 0x0059C880
	static void FreeBuffers();                           // 0x0059C980
	static bool HasBuffers() { return Allocated; }

private:
	static bool Allocated;
};

#endif
