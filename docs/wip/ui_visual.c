// Not exact: three functions of src/age/ui/visual.c. This is about SetPosition and the last SetBlendColor:
// The exe adds and drops a reference to the event data before it makes the datRef for the call, and does it again after it has
// destroyed that (see ui_table.c). The source of these two pairs is not known.
#include "ui/visual.h"
#include <windows.h>

// The exe has a frame of 0x14 bytes, ours 0x10, and the registers differ.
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
	PositionData->X = x;
	PositionData->Y = y;
	SetPosition(datRef<uiEventData>(PositionData));
}

// 0x00562DA0
void uiVisualWithBlendColor::SetBlendColor(const Vector4 &color, int item)
{
	BlendColorData->Color = color;
	SetBlendColor(datRef<uiEventData>(BlendColorData), item);
}
