// The file name and the class name are ours, see railnetwork.h.
#include "mcai/railnetwork.h"

#include <math.h>

#include "vector/mathutil.h"
#include "vector/matrix34.h"

// 0x004FCCD0
aiObstacle::aiObstacle()
{
	Next = 0;
	Previous = 0;
	Cell = 0xffff;
}

// 0x004FCCF0
aiObstacle::~aiObstacle()
{
}

// 0x004FCD00
bool aiObstacle::IsInTheWay(const Vector3 &from, const Vector3 &direction, float distance, const Vector3 &velocity, float margin, float *time)
{
	float cosine = Clamp(fabsf(GetObstacleMatrix().c.Dot(direction)), 0.0f, 1.0f);
	float sine = sqrtf(1.0f - cosine * cosine);
	Vector2 size;
	GetSize(size);
	float length = size.x * sine + size.y * cosine;
	Vector3 toObstacle = GetObstacleMatrix().d;
	toObstacle.Subtract(from);
	float distanceNow = from.Dist(GetObstacleMatrix().d);
	float speed = (velocity.Dot(toObstacle) - GetVelocity().Dot(toObstacle)) / toObstacle.Mag();
	if (speed <= 0.0f)
		return false;
	float seconds = (distanceNow - 2.5f) / speed;
	seconds = Clamp(seconds, 0.0f, 1.0f);
	if (time)
		*time = seconds;
	toObstacle.AddScaled(GetVelocity(), seconds);
	if (fabsf(toObstacle.y) > 5.0f)
		return false;
	if (toObstacle.FlatDot(direction) < 1.0f - length)
		return false;
	float reach = length + distance;
	if (toObstacle.x * toObstacle.x + toObstacle.z * toObstacle.z > reach * reach)
		return false;
	float width = size.x * cosine + size.y * sine;
	if (fabsf(toObstacle.CrossY(direction)) > width + margin)
		return false;
	return true;
}
