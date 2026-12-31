// Part of src/mcfe/neterrormessage.c. The bytes are the same, but the source is a guess: retail reads Error and ignores it, and an if with two
// equal branches is only one way to get that. It stays here until something shows what the original compared.
#include "mcfe/neterrormessage.h"
#include "mcfe/hub.h"
#include "mcfe/msgbox.h"
#include "core/new.h"

// 0x0043F7D0
void mcFeNetErrorMessage::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (sender == Items->MsgBox && event == mcFeMsgBoxClosed)
		if (Error == DuplicateLogon)
			HUB->Back();
		else
			HUB->Back();
}
