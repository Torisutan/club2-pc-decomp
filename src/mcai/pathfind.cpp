#include "mcai/pathfind.h"

// 0x004BA0F0
void aiPathFind::Init(aiSteerSegment *segments, aiSteerSegment *found, aiSteerSegment *found2, int maxSegments)
{
	Segments = segments;
	Found = found;
	Found2 = found2;
	Last = 0;
	MaxSegments = maxSegments;
}

// 0x004BA310
aiPathFind::aiPathFind()
{
	Init(0, 0, 0, 0);
}
