// Not exact yet, from src/age/ph/intersection.cpp: the terms of the sums are in another order.

#include "ph/intersection.h"
#include "vector/matrix34.h"

// 0x005D25B0
void phIntersection::Transform(const Matrix34 &matrix)
{
	Position.Dot(matrix);
	Normal.Dot3x3(matrix);
}
