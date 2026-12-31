// Vector4::ComputePlane (0x00611B60): 7 lines differ, all in the y term of the cross product, where retail loads ac.x first.
// 0x00611B60
void Vector4::ComputePlane(const Vector3 &a, const Vector3 &b, const Vector3 &c)
{
	Vector3 ab, ac, normal;
	ab.Subtract(b, a);
	ac.Subtract(c, a);
	normal.Cross(ab, ac);
	normal.Normalize();
	Set(normal.x, normal.y, normal.z, a.Dot(normal));
}

