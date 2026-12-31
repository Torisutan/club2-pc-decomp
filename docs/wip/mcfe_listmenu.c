// Not exact: one function of src/mcfe/listmenu.c, where the rest of the file is. mcFeListMenuHeading is defined there.
// 5 instructions differ, all of them in the arguments of SetText: the exe loads column, then HeadingItem, then Heading; this loads
// HeadingItem, Heading, then column.
// GetText(), a local for the text, the condition the other way round and a SetText of mcFeListMenuHeading or a function around it change nothing.
#include "mcfe/listmenu.h"
#include "data/unicode.h"
#include "text/stringdata.h"
#include "text/stringtable.h"
#include "ui/base.h"
#include "ui/master.h"

class mcFeListMenuHeading : public datRefCount {
public:
	uiRef<mcUiListMenu> List;            // +0x08
};

// 0x00447060
void mcFeHeadedListMenu::SetHeading(int column, const char *heading)
{
	USES_UNICODE;
	Heading->List->SetText(HeadingItem, column, heading && *heading ? STRINGTABLE.Get(heading)->GetText() : UNICODE_COPY(""));
}

