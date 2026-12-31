// Not exact yet, from src/age/ph/quadtreecell.cpp.
#include "ph/octree.h"

// 11 variants. Retail copies the time first and then compares it with CurrentTime, so the time has a stack slot of its own; it
// also holds start and direction in each other's registers. With "t = tz; if (tz <= CurrentTime) t = tz + 0.0001f;" the copy is right,
// but tz is no longer kept on the x87 stack and the block that returns 0 moves to the end. The rest is the same.
// 0x0059D520
phQuadtreeCell *phQuadtreeCell::FindNextCell(const Vector3 &start, const Vector3 &direction, const Vector3 &inverse, float cellSize,
	const Vector3 &min, const Vector3 &max)
{
	const Vector3 &boxMin = BoxMin[CurrentBox];
	const Vector3 &boxMax = BoxMax[CurrentBox];
	float tx = ((direction.x >= 0.0f ? boxMax.x : boxMin.x) - start.x) * inverse.x;
	float tz = ((direction.z >= 0.0f ? boxMax.z : boxMin.z) - start.z) * inverse.z;
	if (tx >= 1.0f && tz >= 1.0f) {
		CurrentCell = 0;
		return 0;
	}

	float t;
	Vector3 position;
	if (tx < tz) {
		t = tx > CurrentTime ? tx : tx + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.x >= 0.0f)
			position.x += cellSize * 0.5f;
		else
			position.x -= cellSize * 0.5f;
	} else {
		t = tz > CurrentTime ? tz : tz + 0.0001f;
		position.AddScaled(start, direction, t);
		if (direction.z >= 0.0f)
			position.z += cellSize * 0.5f;
		else
			position.z -= cellSize * 0.5f;
	}
	if (t < 0.0f || t > 1.0f || !IsPointInBox(position, min, max)) {
		CurrentCell = 0;
		return 0;
	}

	CurrentBox = 0;
	BoxMin[0] = min;
	BoxMax[0] = max;
	CurrentTime = t;
	return FindCell(position);
}

