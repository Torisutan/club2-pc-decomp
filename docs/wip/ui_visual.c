// Three functions of src/age/ui/visual.c. SetPosition and the last SetBlendColor are byte-equal with CheckReferences; before the color the
// first call stands before the assignment. SetXY should become an inline Set(x, y) of uiPositionEventData: two assignments reload PositionData.
// In the exe the code of CheckReferences is in SetPosition the
// calls at 0x00562C50/0x00562C57 and 0x00562C91/0x00562C98, in the last SetBlendColor the
// calls at 0x00562DAF/0x00562DB6 and 0x00562E15/0x00562E1C.
#include "ui/visual.h"
#include <windows.h>

// Our name and our guess: the exe takes and drops a reference to the event data before it uses it and again after the call. An
// inline function with the datRef by value and an empty body gives exactly these instructions; what it was for is not known
// (a check that no receiver kept the data, which is used again for the next event?). With it SetInteger 0x0055EEA0, SetString
// 0x0055EF10, SetPosition 0x00562C30, SetBlendColor 0x00562DA0, SetShadowColor 0x00563720 and uiTable::PlaceCell 0x005646E0 are
// byte-equal at their places. It is a statement without effect, so these functions wait for the decision of the user.
template <class T> inline void CheckReferences(datRef<T> data) {}
inline void SetXY(uiPositionEventData *data, int x, int y) { data->X = x; data->Y = y; }

// The exe has a frame of 0x14 bytes, ours 0x10, and the registers differ.
// Round 10: 4 variants: constructor, Set, or four ints change nothing (44 lines, 12 masked); shifts in place of LOBYTE and HIBYTE are worse (71).
// 0x00562970
void uiVisualWithBlendColor::SetBlendColor(unsigned int argb, int item)
{
	Vector4 color;
	color.x = LOBYTE(HIWORD(argb)) / 255.0f;
	color.y = HIBYTE(LOWORD(argb)) / 255.0f;
	color.z = LOBYTE(LOWORD(argb)) / 255.0f;
	color.w = HIBYTE(HIWORD(argb)) / 255.0f;
	SetBlendColor(color, item);
}

// 0x00562C30
void uiVisual::SetPosition(int x, int y)
{
	SetXY(&*PositionData, x, y);
	CheckReferences(PositionData);
	SetPosition(datRef<uiEventData>(PositionData));
	CheckReferences(PositionData);
}

// 0x00562DA0
void uiVisualWithBlendColor::SetBlendColor(const Vector4 &color, int item)
{
	CheckReferences(BlendColorData);
	BlendColorData->Color = color;
	SetBlendColor(datRef<uiEventData>(BlendColorData), item);
	CheckReferences(BlendColorData);
}
