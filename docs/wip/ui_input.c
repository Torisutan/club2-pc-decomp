// Not exact: one function of src/age/ui/input.c. The exe keeps both comparisons apart, with a jump to "return true" after the first.
// We get one end for both.
#include "ui/input.h"
#include "ui/base.h"
#include "vector/mathutil.h"

// Is it time to send the event of a key?
// 0x00561760
bool uiInput::IsKeyDue(int key)
{
	if (IsActive() && IsUpdated() && KeysDown[key]) {
		if (!LastKeysDown[key])
			return true;
		if (Repeats[key]) {
			float time = uiBase::GetTime();
			return FirstSend[key] == true ? Abs(SendTimes[key] - time) > RepeatDelay : Abs(SendTimes[key] - time) > RepeatInterval;
		}
	}
	return false;
}
