// The rest of src/mcai/obstacle.cpp.
#include "mcai/railnetwork.h"

#include <math.h>

#include "vector/mathutil.h"
#include "vector/matrix34.h"

// Not exact: 10 versions. Only the place of one pop edi.
// 0x004FCFB0
void aiObstacle::GetCorners(float time, const Vector3 &direction, float margin, Vector3 &nearLeft, Vector3 &farLeft, Vector3 &nearRight,
	Vector3 &farRight)
{
	float cosine = Clamp(fabsf(GetObstacleMatrix().c.Dot(direction)), 0.0f, 1.0f);
	float sine = sqrtf(1.0f - cosine * cosine);
	Vector2 size;
	GetSize(size);
	Vector3 forward(direction.x, direction.y, direction.z);
	forward.Scale(size.x * sine + size.y * cosine);
	Vector3 side(-direction.z, 0.0f, direction.x);
	side.Scale(size.x * cosine + size.y * sine + margin);
	nearLeft = farLeft = nearRight = farRight = GetObstacleMatrix().d;
	nearLeft.Subtract(forward);
	nearLeft.Subtract(side);
	nearRight.Subtract(forward);
	nearRight.Add(side);
	farLeft.Add(forward);
	farLeft.Subtract(side);
	farRight.Add(side);
	farRight.Add(forward);
	Vector3 way;
	way.Scale(GetVelocity(), time);
	nearLeft.Add(way);
	nearRight.Add(way);
	farLeft.Add(way);
	farRight.Add(way);
}
