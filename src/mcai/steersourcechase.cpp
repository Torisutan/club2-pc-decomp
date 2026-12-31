// UpdateRoadPath and FindBoundingRoad are in the messages of the exe. The file name and the other names are ours.
#include "mcai/steersources.h"
#include "mcai/railnetwork.h"

// 0x004C2F10
aiSteerSourceChase::aiSteerSourceChase() : HasTarget(false)
{
	Position.Zero();
	Target.Zero();
	From = 0;
	To = 0;
	Unknown501 = false;
	Unknown50C = 0;
	LastShortcut = 0;
	NextShortcut = 0;
	Unknown500 = true;
}

// 0x004C2F80
aiSteerSourceChase::~aiSteerSourceChase()
{
}

// 0x004C2F90
void aiSteerSourceChase::Clear()
{
	Unknown50C = 0;
	LastShortcut = 0;
	NextShortcut = 0;
}

// 0x004C2FB0
void aiSteerSourceChase::SetTarget(const Vector3 &position, const Vector3 &direction, const Vector3 &target)
{
	Position.Set(position);
	Direction.Set(direction);
	Target.Set(target);
	From = 0;
	To = 0;
	HasTarget = true;
	if (Direction.Mag2() > 0.01f)
		Direction.Normalize();
}

// 0x004C3060
void aiSteerSourceChase::SetTarget(const Vector3 &position, const Vector3 &direction, aiRoad *from, aiRoad *to)
{
	Position.Set(position);
	Direction.Set(direction);
	From = from;
	To = to;
	Target.x = from->Center.x;
	Target.y = 0.0f;
	Target.z = from->Center.y;
	HasTarget = true;
	if (Direction.Mag2() > 0.01f)
		Direction.Normalize();
}

// If a shortcut brings the car nearer to the target by more than half of its length.
// 0x004C3110
bool aiSteerSourceChase::IsShortcutWorth(const Vector2 &target, const aiRoad *from, const aiRoad *to, float length) const
{
	float fromDistance = from->Center.Dist(target);
	float toDistance = to->Center.Dist(target);
	if ((fromDistance - toDistance) / length > 0.5f)
		return true;
	return false;
}

// 0x004C3270
void aiSteerSourceChase::AddTarget()
{
	if (!From) {
		FUN_005c3560();
		LastSegment++;
		Segments[LastSegment].SetUnknownRoad();
		Intersections[NumIntersections++] = LastSegment;
		Segments[LastSegment].Begin(FirstSphere + NumSpheres);
		Vector2 center;
		center.x = Target.x;
		center.y = Target.z;
		aiSteerSphere sphere;
		sphere.Set(center, 5.0f, -1.0f, true, 1);
		AddSphere(LastSegment, sphere);
		Segments[LastSegment].FUN_005c3560();
		FUN_005c3560();
	}
}

// 0x004C3E80
void aiSteerSourceChase::Reset()
{
	aiSteerSource::Reset();
	UpdateRoadPath();
}
