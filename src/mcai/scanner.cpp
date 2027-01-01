// The file name and the names are ours.
#include "mcai/scanner.h"
#include "data/timemgr.h"
#include "vector/mathutil.h"
#include "vector/matrix34.h"

// 0x004BA550
aiScanner::aiScanner()
{
	Offset = 40.0f;
	Radius = 40.0f;
	TurnSpeed = 2.0f;
	Angle = 0.0f;
	Count = 0;
	Position.Set(0.0f, 0.0f, 0.0f);
}

// Merged by LINK with vehStuck::Reset.
// 0x004BA580
void aiScanner::Reset()
{
	Angle = 0.0f;
	Count = 0;
}

// 0x004BA690
bool aiScanner::IsInside(const Vector3 &position) const
{
	return Position.FlatDist2(position) < Radius * Radius;
}

// 0x004BA6D0
void aiScanner::Update(const Matrix34 &matrix)
{
	Update(matrix, matrix.d);
}

// LINK merged what follows with functions of other files.
// 0x005C3560
aiScanner::~aiScanner()
{
}
