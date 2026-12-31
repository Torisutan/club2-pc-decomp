// The file name is ours, see wiresphere.h.
#include "gfx/wiresphere.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"

// 0x005FBF90
void DrawWireSphere(float radius, const Matrix34 &matrix, int segments, bool bothWays)
{
	DrawWireEllipsoid(Vector3(radius, radius, radius), matrix, segments, bothWays);
}

// 0x005FBFD0
void DrawWireSphere(float radius, const Vector3 &center, int segments, bool bothWays)
{
	Matrix34 matrix(M34_IDENTITY);
	matrix.d.Set(center);
	DrawWireSphere(radius, matrix, segments, bothWays);
}
