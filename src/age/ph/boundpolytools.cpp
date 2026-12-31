// File name ours. An own file: phBoundPolygonal::GetNextSegment is compiled without knowing which registers BackupAbyPenetration keeps.
#include "ph/intersection.h"
#include "ph/tolerance.h"

// 0x005BD970
bool IsSimilar(const float &a, const float &b)
{
	if (a > 0.0f) {
		if (a * 0.01f < b && b * 0.01f < a)
			return true;
	} else if (a * 0.01f > b && b * 0.01f > a) {
		return true;
	}
	return false;
}

// 0x005BDE30
void SetBoundTolerance(float tolerance)
{
	BoundTolerance = tolerance;
	ContactTolerance = tolerance * 0.3f;
}

// 0x005BDE50
void BackupAbyPenetration(phSegment &segment, float penetration)
{
	float dist2 = segment.StartPos.Dist2(segment.EndPos);
	if (dist2 > penetration * penetration) {
		segment.StartPos.Subtract(segment.EndPos);
		segment.StartPos.Scale(penetration / sqrtf(dist2) * 1.5f + 1.0f);
		segment.StartPos.Add(segment.EndPos);
	} else {
		segment.StartPos.Scale(2.0f);
		segment.StartPos.Subtract(segment.EndPos);
	}
}
