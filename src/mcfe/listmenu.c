// The file name is in the exe, next to the allocations. Most names of the methods are ours.
#include "mcfe/listmenu.h"
#include "mcfe/colors.h"
#include "mcfe/names.h"
#include "core/new.h"
#include "core/output.h"
#include "data/unicode.h"
#include "gfx/texture.h"
#include "ui/base.h"
#include "ui/master.h"

// #line gives an allocation its original line number, which the exe holds.

class mcFeListMenuHeading : public datRefCount {
public:
	uiRef<mcUiListMenu> List;            // +0x08
};

// 0x00446530
mcFeListMenu::mcFeListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap)
	: mcUiListMenu(name, columnCount, maxItems, priority, buffered, font, wordWrap), IgnoresMessageMode(false),
	HasCursorColor(false)
{
	CursorColor.Zero();
	X = 480;
	Y = 340;
	SlideInOffScreenPos = 1024;
}

// 0x004465B0
mcFeListMenu::~mcFeListMenu()
{
}

// 0x004465C0
void mcFeListMenu::Init()
{
	mcUiListMenu::Init();
}

// 0x004465D0
mcFeHostListMenu::mcFeHostListMenu(const char *name, int priority) : mcFeListMenu(name, 7, 50, priority, true, "navigator_largest", false)
{
	Textures[TextureNone] = 0;
	Textures[TexturePingError] = gfxGetTexture("ui_ping_error", true, false);
	Textures[TexturePingUnknown] = gfxGetTexture("ui_ping_unknown", true, false);
	Textures[TexturePingPending] = gfxGetTexture("ui_ping_pending", true, false);
	Textures[TexturePing0] = gfxGetTexture("ui_ping_0", true, false);
	Textures[TexturePing1] = gfxGetTexture("ui_ping_1", true, false);
	Textures[TexturePing2] = gfxGetTexture("ui_ping_2", true, false);
	Textures[TexturePing3] = gfxGetTexture("ui_ping_3", true, false);
	Textures[TexturePing4] = gfxGetTexture("ui_ping_4", true, false);
	Textures[TexturePadlock] = gfxGetTexture("ui_padlock", true, false);
	SetImageColumn(0);
	SetImageColumn(1);
	SetTextColumn(2, 16);
	SetTextColumn(3, 16);
	SetTextColumn(4, 28);
	SetTextColumn(5, 4);
	SetTextColumn(6, 20);
	CreateTexts();
}

// 0x00446760
mcFeHostListMenu::~mcFeHostListMenu()
{
	for (int i = 0; i < TextureCount; i++) {
		if (Textures[i])
			gfxReleaseTexture(Textures[i]);
	}
}

// 0x00446C70
mcFeSavegameSelectListMenu::mcFeSavegameSelectListMenu(const char *name, int priority)
	: mcFeListMenu(name, 1, 15, priority, true, "navigator_largest", true)
{
	SetTextColumn(0, 256);
	CreateTexts();
}

// 0x00446D00
mcFeSavegameSelectListMenu::~mcFeSavegameSelectListMenu()
{
}

// 0x00446E60
void mcFeSavegameSelectListMenu::AddText(__int64 key, const wchar_t *text, int flags)
{
	Item *item = AddItem(key, flags);
	SetText(item, 0, text);
}

// 0x00446E90
mcFeLanguageSelectListMenu::mcFeLanguageSelectListMenu(const char *name, int priority)
	: mcFeListMenu(name, 1, 5, priority, false, "navigator_largest", false)
{
	SetTextColumn(0, 32);
	CreateTexts();
}

// 0x00446F10
mcFeLanguageSelectListMenu::~mcFeLanguageSelectListMenu()
{
}

// 0x00446F20
void mcFeLanguageSelectListMenu::AddLanguage(__int64 key, const char *name, int flags)
{
	USES_UNICODE;
	Item *item = AddItem(key, flags);
	SetText(item, 0, UNICODE_COPY(name));
}

// 0x00447320
mcFeHeadedListMenu::mcFeHeadedListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font,
	bool wordWrap) : mcFeListMenu(name, columnCount, maxItems, priority, buffered, font, wordWrap)
{
	char headingName[128];
	formatf(headingName, sizeof(headingName), "%s_heading", name);
#line 61
	mcFeListMenuHeading *heading = Heading = NEW mcFeListMenuHeading;
	heading->List = NEW mcUiListMenu(headingName, columnCount, 1, priority, buffered, font, wordWrap);
	for (int i = 0; i < columnCount; i++)
		heading->List->SetTextColumn(i, 64);
	heading->List->CreateTexts();
	HeadingItem = Heading->List->AddItem(0, ItemDisabled);
}

// 0x00446FB0
mcFeHeadedListMenu::~mcFeHeadedListMenu()
{
}

// 0x00446FD0
void mcFeHeadedListMenu::Draw()
{
	mcFeListMenu::Draw();
	Heading->List->Draw();
}

// 0x00446FF0
void mcFeHeadedListMenu::Show()
{
	mcFeListMenu::Show();
	Heading->List->Show();
}

// 0x00447010
void mcFeHeadedListMenu::Hide()
{
	mcFeListMenu::Hide();
	Heading->List->Hide();
}

// 0x00447030
bool mcFeHeadedListMenu::IsMoving()
{
	return mcFeListMenu::IsMoving() || Heading->List->IsMoving();
}

// 0x00447060, SetHeading, is in docs/wip/mcfe_listmenu.c.

// 0x004470C0
void mcFeHeadedListMenu::SetImageColumn(int column, const char *heading)
{
	mcFeListMenu::SetImageColumn(column);
	SetHeading(column, heading);
}

// 0x004470E0
void mcFeHeadedListMenu::SetTextColumn(int column, int length, const char *heading)
{
	mcFeListMenu::SetTextColumn(column, length);
	SetHeading(column, heading);
}

// 0x00447170
void mcFeListMenu::Update()
{
	if (IsActive()) {
		uiRef<uiWidget> colors;
		if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors")) {
			SetColor(ColorRegular, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::ListMenuRegular, IgnoresMessageMode));
			if (HasCursorColor)
				SetColor(ColorCursor, CursorColor);
			else
				SetColor(ColorCursor, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::ListMenuCursor, IgnoresMessageMode));
			SetColor(ColorMultiplier, static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::ListMenuMessageModeMultiplier, IgnoresMessageMode));
		}
	}
	mcUiListMenu::Update();
}

// 0x00447280
void mcFeHeadedListMenu::Update()
{
	mcFeListMenu::Update();
	uiRef<uiWidget> colors;
	if (uiBase::Get()->Find(mcFeNames::Colors, colors, "mcFeColors"))
		Heading->List->SetColor(ColorCursor,
			static_cast<mcFeColors &>(*colors).GetColor(mcFeColors::HeadingTextRegular, IgnoresMessageMode));
	Heading->List->Update();
}
