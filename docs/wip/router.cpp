// The rest of src/mcai/router.cpp.
#include "mcai/railnetwork.h"
#include <float.h>
#include <malloc.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "vector/mathutil.h"

// Adds the roads of a cell that are not in the list yet.
#define ADD_ROADS(column, row) \
	{ \
		int cell = (row) * NumColumns + (column); \
		int count = RoadCounts[cell]; \
		int index = FirstRoads[cell]; \
		for (int i = 0; i < count && numRoads < 8; i++) { \
			int j; \
			for (j = 0; j < numRoads; j++) { \
				if (roads[j] == CellRoads[index + i]) \
					break; \
			} \
			if (j >= numRoads) \
				roads[numRoads++] = CellRoads[index + i]; \
		} \
	}

// Not exact: 9 versions. Only the place of two locals on the stack is different, and the last Min computes NumRows - 1 twice in the exe.
// Round 10, 8 more (?:, macros for the minimum and maximum, a local for the row, the index of RoadCounts written twice): still 41 lines.
// 0x00500880
unsigned short aiRouter::FindRailAround(const Vector3 &position)
{
	int column = (int)(position.x - Min.x) / CellSize;
	int row = (int)(position.z - Min.z) / CellSize;
	if (column >= 0 && column < NumColumns && row >= 0 && row < NumRows) {
		unsigned short roads[8];
		int numRoads = 0;
		for (int radius = 1; radius < 10 && numRoads < 8; radius++) {
			for (int ring = 1; ring <= radius && numRoads < 8; ring++) {
				for (int y = ::Max(row - ring, 0); y <= ::Min(row + ring, NumRows - 1); y++) {
					ADD_ROADS(::Max(column - ring, 0), y)
					ADD_ROADS(::Min(column + ring, NumColumns - 1), y)
				}
				for (int x = ::Max(column - ring + 1, 0); x <= ::Min(column + ring - 1, NumColumns - 1); x++) {
					ADD_ROADS(x, ::Max(row - ring, 0))
					ADD_ROADS(x, ::Min(row + ring, NumRows - 1))
				}
			}
		}
		float nearest = FLT_MAX;
		unsigned short rail = 0xffff;
		for (int i = 0; i < numRoads; i++) {
			const aiRoad *road = RAILNETWORK->GetRoad(roads[i]);
			for (int j = 0; j < road->NumRails; j++) {
				unsigned short candidate = road->Rails[j];
				float distance = FindRailDistance(RAILNETWORK->GetRail(candidate), position, true, true);
				if (distance < nearest) {
					nearest = distance;
					rail = candidate;
				}
			}
		}
		return rail;
	}
	return 0xffff;
}
