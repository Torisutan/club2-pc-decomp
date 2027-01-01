// Two functions of src/age/ui/variable.c, byte-equal with CheckReferences. In the exe its code is in SetInteger the
// calls at 0x0055EEB9/0x0055EEC0 and 0x0055EEF7/0x0055EEFE, in SetString the
// calls at 0x0055EF29/0x0055EF30 and 0x0055EF67/0x0055EF6E.
#include "ui/variable.h"

// Our name and our guess: the exe takes and drops a reference to the event data before it uses it and again after the call. An
// inline function with the datRef by value and an empty body gives exactly these instructions; what it was for is not known
// (a check that no receiver kept the data, which is used again for the next event?). With it SetInteger 0x0055EEA0, SetString
// 0x0055EF10, SetPosition 0x00562C30, SetBlendColor 0x00562DA0, SetShadowColor 0x00563720 and uiTable::PlaceCell 0x005646E0 are
// byte-equal at their places. It is a statement without effect, so these functions wait for the decision of the user.
template <class T> inline void CheckReferences(datRef<T> data) {}

// 0x0055EEA0
void uiVariable::SetInteger(int value)
{
	IntegerData->Value = value;
	CheckReferences(IntegerData);
	SetInteger(datRef<uiEventData>(IntegerData));
	CheckReferences(IntegerData);
}

// 0x0055EF10
void uiVariable::SetString(const char *string)
{
	StringData->Value = string;
	CheckReferences(StringData);
	SetString(datRef<uiEventData>(StringData));
	CheckReferences(StringData);
}
