#ifndef VECTOR_MATHUTIL_H
#define VECTOR_MATHUTIL_H

// The file name is ours, and so are all names but Approach.

inline float Min(float a, float b)
{
	return a < b ? a : b;
}

inline float Max(float a, float b)
{
	return a > b ? a : b;
}

inline float Max(float a, float b, float c)
{
	if (a > b)
		return c > a ? c : a;
	return c > b ? c : b;
}

inline float Clamp(float a, float low, float high)
{
	return a < low ? low : a > high ? high : a;
}

inline float Sign(float a)
{
	return a > 0.0f ? 1.0f : a < 0.0f ? -1.0f : 0.0f;
}

// Moves value towards goal. Returns whether it got there. The exe has a copy that is not inlined at 0x0046A310.
inline bool Approach(float &value, float goal, float rate, float seconds)
{
	if (value < goal) {
		value += rate * seconds;
		if (value > goal)
			value = goal;
	} else if (value > goal) {
		value -= rate * seconds;
		if (value < goal)
			value = goal;
	}
	return value == goal;
}

#endif
