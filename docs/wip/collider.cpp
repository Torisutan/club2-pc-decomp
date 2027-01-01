// phCollider::ComputeMaxMove: only the order of the first two squares of speed2 differs (retail x * x first, we get z * z first).
#include "ph/collider.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"

// An object that moves less than this in a frame does not need the tests for fast objects.
float phCollider::SlowMove = 0.0105f;

// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: 6 variants. Retail adds the squares of the filtered velocity as x, y, z; Mag2(x, y, z) leaves 8 lines.
// Round 10: Dot, DotProduct and Length2 leave the same 8; a second vector for the filtered velocity: 58.
// 0x005919A0
bool phCollider::ComputeMaxMove()
{
	Vector3 size(Max(Bound->Max.x, -Bound->Min.x), Max(Bound->Max.y, -Bound->Min.y), Max(Bound->Max.z, -Bound->Min.z));
	Vector3 velocity;
	velocity.Set(InertialCS->AngVelocity);
	velocity.Abs(velocity);
	MaxMove = (size.y + size.z) * velocity.x + (size.x + size.z) * velocity.y + (size.x + size.y) * velocity.z;
	InertialCS->GetFilteredVelocity(velocity);
	float speed2 = velocity.Mag2();
	if (speed2 > 0.0f)
		MaxMove += sqrtf(speed2);
	MaxMove *= datTimeManager::GetSeconds();
	bool slow = MaxMove < SlowMove;
	IsSlow = slow;
	return slow;
}
