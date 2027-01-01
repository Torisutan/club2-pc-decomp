// File name ours. An own file: phBoundPolygonal::GetNextSegment is compiled without knowing which registers BackupAbyPenetration keeps.
#include "ph/intersection.h"
#include "ph/tolerance.h"

float BoundTolerance = 0.035f;                           // 0x00674374
float ContactTolerance = 0.035f * 0.3f;                    // 0x00674378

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

// How far a point moved, from the matrices of the last frame and of this one. The point is in the world, in this frame.
// 0x005BDD50
void FUN_005bdd50(const Matrix34 &last, const Matrix34 &matrix, const Vector3 &point, Vector3 &moved)
{
	Vector3 local;
	last.UnTransform(point, local);
	Matrix34 difference;
	difference.Subtract(last, matrix);
	moved.Dot(local, difference);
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
