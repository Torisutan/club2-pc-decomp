// Not exact: one function of src/age/ui/text.c.
// The exe adds and drops a reference to the event data before it makes the datRef for the call, and does it again after it has
// destroyed that (see ui_table.c). The source of these two pairs is not known.
#include "ui/text.h"

// 0x00563720
void uiText::SetShadowColor(const Vector4 &color, int item)
{
	BlendColorData->Color = color;
	SetShadowColor(datRef<uiEventData>(BlendColorData), item);
}
