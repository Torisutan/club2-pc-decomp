// The rest of src/mcai/trafficlight.cpp.
#include "mcai/trafficlight.h"
#include <float.h>
#include <malloc.h>
#include <string.h>
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "mcai/ambienttraffic.h"
#include "mcai/railnetwork.h"
#include "mcbanger/archetype.h"
#include "mcbanger/banger.h"
#include "mclevel/glows.h"
#include "mclevel/level.h"

// Not exact: ebx and edi (the counter z and the position) are the other way round, all else is the same. 9 versions tried.
// 0x004FD3F0
aiTrafficLight *aiTrafficLightMgr::FindNearest(const Vector3 &position) const
{
	aiTrafficLight *nearest = 0;
	float distance = FLT_MAX;
	int lastZ = (LEVEL->CellsZ >> 2) - 1;
	int lastX = (LEVEL->CellsX >> 2) - 1;
	for (int z = 0; z <= lastZ; z++) {
		for (int x = 0; x <= lastX; x++) {
			for (aiTrafficLight *light = Cells[GetCell(x, z)]; light; light = light->NextInCell) {
				Vector3 offset;
				offset.x = light->Matrix.d.x - position.x;
				offset.y = light->Matrix.d.y - position.y;
				offset.z = light->Matrix.d.z - position.z;
				float distance2 = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
				if (distance2 < distance) {
					distance = distance2;
					nearest = light;
				}
			}
		}
	}
	return nearest;
}
