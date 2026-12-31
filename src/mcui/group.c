// The file name is in the exe. For the other names see the header.
#include "mcui/group.h"
#include "ui/base.h"
#include "ui/variable.h"

// 0x004633F0
uiRef<uiVariable> mcUiGroup::FindVariable(const char *name)
{
	return static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(name, "uiVariable"));
}
