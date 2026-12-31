// Not exact: two functions of src/age/ui/variable.c.
// The exe adds and drops a reference to the event data before it makes the datRef for the call, and does it again after it has
// destroyed that (see ui_table.c). The source of these two pairs is not known.
#include "ui/variable.h"

// 0x0055EEA0
void uiVariable::SetInteger(int value)
{
	IntegerData->Value = value;
	SetInteger(datRef<uiEventData>(IntegerData));
}

// 0x0055EF10
void uiVariable::SetString(const char *string)
{
	StringData->Value = string;
	SetString(datRef<uiEventData>(StringData));
}
