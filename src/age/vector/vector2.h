#ifndef VECTOR_VECTOR2_H
#define VECTOR_VECTOR2_H

#include <math.h>

class Vector2 {
public:
	float x, y;

	Vector2() {}
	Vector2(float X, float Y) : x(X), y(Y) {}

	void Set(float X, float Y) { x = X; y = Y; }
	void Zero() { x = y = 0.0f; }
	void Average(const Vector2 &a, const Vector2 &b) { x = (a.x + b.x) * 0.5f; y = (a.y + b.y) * 0.5f; }
	float Dist2(const Vector2 &v) const
	{
		float dx = x - v.x;
		float dy = y - v.y;
		return dx * dx + dy * dy;
	}
	float Dist(const Vector2 &v) const { return sqrtf(Dist2(v)); }
	void Lerp(float t, const Vector2 &a, const Vector2 &b)
	{
		x = (b.x - a.x) * t + a.x;
		y = (b.y - a.y) * t + a.y;
	}
	void Print(const char *caption) const;
};

#endif
