// One function of src/age/ui/text.c, byte-equal with CheckReferences: 0x00563720. Here the first call stands before the assignment.
// In the exe its code is the calls at 0x0056372F/0x00563736 and 0x00563795/0x0056379C.
#include "ui/text.h"

// Our name and our guess: the exe takes and drops a reference to the event data before it uses it and again after the call. An
// inline function with the datRef by value and an empty body gives exactly these instructions; what it was for is not known
// (a check that no receiver kept the data, which is used again for the next event?). With it SetInteger 0x0055EEA0, SetString
// 0x0055EF10, SetPosition 0x00562C30, SetBlendColor 0x00562DA0, SetShadowColor 0x00563720 and uiTable::PlaceCell 0x005646E0 are
// byte-equal at their places. It is a statement without effect, so these functions wait for the decision of the user.
template <class T> inline void CheckReferences(datRef<T> data) {}

// 0x00563720
void uiText::SetShadowColor(const Vector4 &color, int item)
{
	CheckReferences(BlendColorData);
	BlendColorData->Color = color;
	SetShadowColor(datRef<uiEventData>(BlendColorData), item);
	CheckReferences(BlendColorData);
}
