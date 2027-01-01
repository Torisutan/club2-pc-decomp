// The rest of src/mcai/road.cpp.
#include "mcai/railnetwork.h"
#include <float.h>
#include <malloc.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "mcgame/mcdata.h"
#include "vector/geometry.h"
#include "vector/mathutil.h"

// Not exact: only the base and the index of two addresses are the other way round (4 instructions, [ebx+edx]). 10 versions tried.
// 0x004FFF90
int aiRoad::FindCurb(const Vector3 &position, Vector3 &from, Vector3 &to, float &distance) const
{
	distance = FLT_MAX;
	for (int side = 0; side < 2; side++) {
		for (int i = 0; i < NumPoints[side] - 1; i++) {
			float part = FUN_00610830(Points[side][i].Position, Points[side][i + 1].Position - Points[side][i].Position, position);
			if (part < 0.0f || part > 1.0f)
				continue;
			if (position.FlatDist2(Points[side][i].Position) < 16.0f || position.FlatDist2(Points[side][i + 1].Position) < 16.0f)
				continue;
			if (fabsf(position.y - Lerp(part, Points[side][i].Position.y, Points[side][i + 1].Position.y)) > 3.0f)
				continue;
			Vector3 direction = Points[side][i + 1].Position;
			direction.Subtract(Points[side][i].Position);
			direction.Normalize();
			Vector3 offset = position;
			offset.Subtract(Points[side][i].Position);
			float behind = direction.CrossY(offset);
			if (behind < 0.0f && behind > -30.0f) {
				from = Points[side][i].Position;
				to = Points[side][i + 1].Position;
				distance = behind;
				if (behind < -2.0f)
					return 2;
				return 1;
			}
			if (behind < distance)
				distance = behind;
		}
	}
	return 0;
}
