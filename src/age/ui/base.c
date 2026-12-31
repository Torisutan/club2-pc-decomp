// The file name is in the exe, next to the allocations. Only the functions from 0x0055E5E0 on are here, the others are still to do.
// All names are ours, except uiBase.
#include "ui/base.h"
#include "ui/bitmap.h"
#include "ui/image.h"
#include "ui/input.h"
#include "core/output.h"
#include "text/stringtable.h"

// #line gives an allocation its original line number, which the exe holds.

// 0x0055E5E0
uiBase::uiBase(const char *name)
	: uiWidget(name ? name : "~Base", 0, false, false), Language(0), FlagsMask(0), UpdateCount(0), NextId(1), Initialized(false),
	  Loaded(false), OwnsStringTable(false), Dying(false)
{
	Instance = this;
	Id = NextId++;
	char masterName[100];
	formatf(masterName, sizeof(masterName), "%s%s-GlobalMaster", Name->Get()[0] == '~' ? "" : "~", Name->Get());
	RefCount++;
#line 43
	GlobalMaster = NEW uiMaster(masterName, 0, false);
	RefCount--;
	StringTable[0] = '\0';
	NextNumber = 1;
#line 49
	LanguageData = NEW uiLanguageEventData;
	if (!STRINGTABLE.IsInitialized()) {
		STRINGTABLE.Init();
		OwnsStringTable = true;
	}
	txtStringTable::MissingMode = txtStringTable::MISSING_MARK;
	SetDirectory("tune/ui");
	Masters.push_back(GlobalMaster);
	uiInput::InitClass();
	uiImage::InitClass();
	uiBitmap::InitClass();
}

// 0x0055E8E0
void uiBase::PushMaster(const uiRef<uiMaster> &master)
{
	Masters.push_back(master);
}
