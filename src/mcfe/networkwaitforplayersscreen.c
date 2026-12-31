// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/networkwaitforplayersscreen.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/random.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "data/unicode.h"
#include "gfx/texture.h"
#include "mcfe/internet.h"
#include "mcgame/cardamage.h"
#include "mcgame/netmgr.h"
#include "mcgame/netpacket.h"
#include "mcui/mouse.h"
#include "text/fonttex.h"
#include "text/stringtable.h"
#include "ui/input.h"

class mcFeNetworkWaitForPlayersWidgets : public datRefCount {
public:
	int Unknown08[18];
	uiRef<mcFePlayerListMenu> Players;   // +0x50
	int Unknown54[2];
	uiRef<mcFeChatListMenu> Chat;        // +0x5C
	int Unknown60[3];
};

// 0x00421610
bool mcFeNetworkWaitForPlayersScreen::AcceptsInput()
{
	return !IsMoving() && !Unknown1BB && (State == StateWaiting || State == State16 || State == StateJoining || State == StateSearching);
}

// 0x00421650
bool mcFeNetworkWaitForPlayersScreen::HasAcceptSound()
{
	return State == StateWaiting && NETMGR->GetMyIndex() == 0 && CountdownStart <= 0;
}

// 0x00421680
void mcFeNetworkWaitForPlayersScreen::ReceivedNewCustomRace()
{
	Displayf("mcFeNetworkWaitForPlayersScreen::ReceivedNewCustomRace");
	NextRace.Unknown039 = true;
}

// 0x004216A0
void mcFeNetworkWaitForPlayersScreen::HandleHostInfo(netPacket *packet, const netAddress &from)
{
	USES_UNICODE;
	if (State != StateSearching) {
		Warningf("Got HOST_INFO but we're not searching for a host");
		return;
	}
	const wchar_t *name = PlayerName;
	if (!wcslen(name)) {
		if (strlen(ProfileName))
			name = UNICODE_COPY(ProfileName);
		else
			name = UNICODE_COPY("Player");
	}
	State = StateJoining;
	StateTime = datTimeManager::GetElapsedTime();
	NETMGR->SetPublicIP(0);
	NETMGR->SetRanked(false);
	NETMGR->Join(from, name, 0, 0, 0, 0);
}

// 0x004217A0
void mcFeNetworkWaitForPlayersScreen::Leave()
{
	mcFEHub *hub = HUB;
	if (NETMGR->IsActive()) {
		if (NETMGR->GetMyIndex() == 0)
			NETMGR->Quit(QUIT_HOST_LEFT);
		else
			NETMGR->Quit(QUIT_LEFT);
	}
	hub->Back();
	State = StateLeft;
	HasRaceConfig = false;
}

// 0x00421920
void mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers()
{
	int red = 0;
	int blue = 0;
	int i;
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i)) {
			switch (NextRace.Players[i].Team) {
				case 0:
					break;
				case 1:
					red++;
					break;
				case 2:
					blue++;
					break;
				default:
					Quitf("mcFeNetworkWaitForPlayersScreen::AutoAssignColorsForNeutralTeamMembers(): Unsupported team color");
					break;
			}
		}
	}
	for (i = 0; i < NextRace.NumPlayers; i++) {
		if (NETMGR->IsValid(i) && NextRace.Players[i].Team == 0) {
			if (red < blue) {
				NextRace.Players[i].Team = 1;
				red++;
			} else if (red > blue) {
				NextRace.Players[i].Team = 2;
				blue++;
			} else if (LocalRandom.irand() % 2 == 0) {
				NextRace.Players[i].Team = 1;
				red++;
			} else {
				NextRace.Players[i].Team = 2;
				blue++;
			}
		}
	}
}

// 0x00421A10
void mcFeNetworkWaitForPlayersScreen::Draw()
{
	mcUiGroup::Draw();
	mcFeInternet::Draw();
}

// 0x00421A20
void mcFeNetworkWaitForPlayersScreen::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "%s.DescriptionTextColor", Name->Get());
	parser.AddValue(name, &DescriptionTextColor);
	formatf(name, sizeof(name), "%s.WaitingForDataTextColor", Name->Get());
	parser.AddValue(name, &WaitingForDataTextColor);
	formatf(name, sizeof(name), "%s.RaceStartingTextColor", Name->Get());
	parser.AddValue(name, &RaceStartingTextColor);
	formatf(name, sizeof(name), "%s.TextShadowColor", Name->Get());
	parser.AddValue(name, &TextShadowColor);
	formatf(name, sizeof(name), "%s.DescriptionTextShadowColor", Name->Get());
	parser.AddValue(name, &DescriptionTextShadowColor);
	formatf(name, sizeof(name), "%s.TextScale", Name->Get());
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "%s.RaceStartTextScale", Name->Get());
	parser.AddValue(name, &RaceStartTextScale);
	formatf(name, sizeof(name), "%s.ShadowOffsetX", Name->Get());
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "%s.ShadowOffsetY", Name->Get());
	parser.AddValue(name, &ShadowOffsetY);
	DescriptionTextAnim.FileIO(parser, "DescriptionTextAnim");
	WaitingForDataTextAnim.FileIO(parser, "WaitingForDataTextAnim");
	RaceStartingAnimConfig.FileIO(parser, "RaceStartingAnimConfig");
}

// 0x00421C40
mcFePlayerListMenu::mcFePlayerListMenu(const char *name, int priority)
	: mcUiListMenu(name, NumColumns, mcRaceConfig::MaxPlayers, priority, true, "navigator_largest", false), Multiplier(1.0f, 1.0f, 1.0f, 1.0f)
{
	Textures[TextureNone] = 0;
	Textures[TextureArrowLeft] = gfxGetTexture("ui_arrowleft", true, false);
	Textures[TextureArrowRight] = gfxGetTexture("ui_arrowright", true, false);
	Textures[TexturePingError] = gfxGetTexture("ui_ping_error", true, false);
	Textures[TexturePingUnknown] = gfxGetTexture("ui_ping_unknown", true, false);
	Textures[TexturePingPending] = gfxGetTexture("ui_ping_pending", true, false);
	Textures[TexturePing0] = gfxGetTexture("ui_ping_0", true, false);
	Textures[TexturePing1] = gfxGetTexture("ui_ping_1", true, false);
	Textures[TexturePing2] = gfxGetTexture("ui_ping_2", true, false);
	Textures[TexturePing3] = gfxGetTexture("ui_ping_3", true, false);
	Textures[TexturePing4] = gfxGetTexture("ui_ping_4", true, false);
	SetTextColumn(ColumnName, 35);
	SetImageColumn(ColumnLeft);
	SetTextColumn(ColumnCar, 30);
	SetImageColumn(ColumnRight);
	SetImageColumn(ColumnConnection);
	TeamColors[0].Set(0.5f, 0.5f, 0.5f, 1.0f);
	TeamColors[1].Set(0.7f, 0.1f, 0.1f, 1.0f);
	TeamColors[2].Set(0.1f, 0.1f, 0.7f, 1.0f);
	CursorTeamColors[0].Set(0.7f, 0.7f, 0.7f, 1.0f);
	CursorTeamColors[1].Set(0.8f, 0.2f, 0.2f, 1.0f);
	CursorTeamColors[2].Set(0.2f, 0.2f, 0.8f, 1.0f);
	CreateTexts();
	RowCount = 0;
	CanChangeCar = false;
	CarChangeTime = 0.0f;
}

// 0x00421F00
mcFePlayerListMenu::~mcFePlayerListMenu()
{
	for (int i = 0; i < TextureCount; i++)
		gfxReleaseTexture(Textures[i]);
}

// 0x00421F40
void mcFePlayerListMenu::AddPlayer(__int64 key, const wchar_t *name, int car, bool local, bool valid, int connection, int unused)
{
	int flags = 0;
	if (!valid)
		flags = ItemDisabled;
	Item *item = AddItem(key, flags);
	int texture = TextureNone;
	switch (connection) {
		case mcFeInternet::PING_NONE:
			texture = TextureNone;
			break;
		case mcFeInternet::PING_ERROR:
			texture = TexturePingError;
			break;
		case mcFeInternet::PING_UNKNOWN:
			texture = TexturePingUnknown;
			break;
		case mcFeInternet::PING_PENDING:
			texture = TexturePingPending;
			break;
		case mcFeInternet::PING_MORE:
			texture = TexturePing0;
			break;
		case mcFeInternet::PING_200:
			texture = TexturePing1;
			break;
		case mcFeInternet::PING_150:
			texture = TexturePing2;
			break;
		case mcFeInternet::PING_100:
			texture = TexturePing3;
			break;
		case mcFeInternet::PING_50:
			texture = TexturePing4;
			break;
	}
	SetTexture(item, ColumnConnection, Textures[texture]);
	SetText(item, ColumnName, name);
	if (local && GetCursorRow() == RowCount) {
		SetTexture(item, ColumnLeft, Textures[TextureArrowLeft]);
		SetTexture(item, ColumnRight, Textures[TextureArrowRight]);
		LocalRow = RowCount;
	} else {
		SetTexture(item, ColumnLeft, Textures[TextureNone]);
		SetTexture(item, ColumnRight, Textures[TextureNone]);
	}
	if (car < 32) {
		char identifier[80];
		formatf(identifier, sizeof(identifier), "CM_%s", CarNames[car]);
		SetText(item, ColumnCar, STRINGTABLE.Get(identifier)->Text);
	}
	if (valid)
		ValidMask |= 1 << RowCount;
	RowCount++;
}

// 0x004220F0
void mcFePlayerListMenu::Reset()
{
	Clear(false);
	CarChangeTime = 0.0f;
}

// 0x00422110
void mcFePlayerListMenu::Clear(bool onlyNext)
{
	mcUiListMenu::Clear(onlyNext);
	RowCount = 0;
	ValidMask = 0;
}

// Tells the others the car, not before the player has stopped to change it unless now is true.
// 0x00422130
void mcFePlayerListMenu::SendCar(bool now)
{
	if (CarChangeTime > 0.0f || now) {
		mcRaceConfig::Player &player = NextRace.Players[NETMGR->GetMyIndex()];
		NETMGR->SendPlayerConfig(player.Car, player.Paint, mcPlayerConfigPacket::CAR_AND_PAINT);
		CarChangeTime = 0.0f;
	}
}

// 0x00422190
bool mcFePlayerListMenu::IsMouseOnArrow(bool left)
{
	int top, first, last;
	int row = GetCursorRow();
	mcUiMouse *mouse = mcUiMouse::Instance;
	int mouseX = mouse->GetX();
	int mouseY = mouse->GetY();
	int x = X;
	int column = left ? ColumnLeft : ColumnRight;
	if (row == LocalRow) {
		for (int i = 0; i < column; i++)
			x += Columns[i].Width;
		if (mouseX >= x && mouseX <= x + Columns[column].Width) {
			GetVisibleRows(CurrentList, row, Y, top, first, last);
			int y = (row - first) * RowHeight + top;
			return mouseY > y && mouseY < y + RowHeight;
		}
	}
	return false;
}

// 0x00422280
void mcFePlayerListMenu::GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse)
{
	if (NETMGR->IsValid(row) && (NextRace.Teams == 2 || NextRace.Teams == 3)) {
		int team = NextRace.Players[row].Team;
		float teamPulse = Abs(sinf(datTimeManager::GetElapsedTime() * CursorPulseSpeed));
		if (row == cursorRow)
			color.Lerp(teamPulse * progress, TeamColors[team], CursorTeamColors[team]);
		else if (row == lastCursorRow)
			color.Lerp(1.0f - progress, TeamColors[team], CursorTeamColors[team]);
		else
			color = TeamColors[team];
		color.Multiply(Multiplier);
	} else {
		mcUiListMenu::GetItemColor(color, row, cursorRow, lastCursorRow, progress, pulse);
	}
}

// 0x004223C0
void mcFePlayerListMenu::FileIO(datParser &parser)
{
	mcUiListMenu::FileIO(parser);
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	char name[100];
	formatf(name, sizeof(name), "%sTeamColorRed", prefix);
	parser.AddValue(name, &TeamColors[1]);
	formatf(name, sizeof(name), "%sTeamColorBlue", prefix);
	parser.AddValue(name, &TeamColors[2]);
	formatf(name, sizeof(name), "%sTeamColorUndecided", prefix);
	parser.AddValue(name, &TeamColors[0]);
	formatf(name, sizeof(name), "%sCursorTeamColorRed", prefix);
	parser.AddValue(name, &CursorTeamColors[1]);
	formatf(name, sizeof(name), "%sCursorTeamColorBlue", prefix);
	parser.AddValue(name, &CursorTeamColors[2]);
	formatf(name, sizeof(name), "%sCursorTeamColorUndecided", prefix);
	parser.AddValue(name, &CursorTeamColors[0]);
}

// 0x00422540
mcFeChatListMenu::mcFeChatListMenu(const char *name, int priority)
	: mcFeListMenu(name, 1, MaxLines, priority, true, "navigator_largest", false)
{
	SetTextColumn(0, LineLength);
	CreateTexts();
	LineCount = 0;
	LineColors[0].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[1].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[2].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[3].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[4].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[5].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[6].Set(0.75f, 0.75f, 0.75f, 1.0f);
	LineColors[7].Set(0.75f, 0.75f, 0.75f, 1.0f);
	IgnoresMessageMode = true;
}

// 0x00422660
mcFeChatListMenu::~mcFeChatListMenu()
{
}

// 0x00422670
void mcFeChatListMenu::Update()
{
	Clear(true);
	for (unsigned int i = 0; i < LineCount; i++) {
		Item *item = mcFeListMenu::AddItem(i, 0);
		SetText(item, 0, Lines[i]);
	}
	mcFeListMenu::Update();
}

// Breaks the message into lines and moves the old lines up.
// 0x004226C0
void mcFeChatListMenu::AddItem(int player, const wchar_t *name, const char *text)
{
	USES_UNICODE;
	wchar_t message[200];
	wcscpy(message, name);
	wcscat(message, UNICODE_COPY(": "));
	wcscat(message, UNICODE_COPY(text));

	int length = wcslen(message);
	const wchar_t *line = message;
	float zoom = TextZoom;
	int maxWidth = Columns[0].Width - 1;
	short *glyphs = (short *)_alloca(length * sizeof(short));
	int nameLength = wcslen(name) + 1;
	int i;
	for (i = 0; i < length; i++) {
		wchar_t c = message[i];
		glyphs[i] = -1;
		if (c == '\n' || c == '\r' || c == ' ')
			continue;
		if (c < 256 && Font->GetLastAscii() > 0) {
			unsigned short glyph = Font->GetAsciiGlyph(c);
			if (Font->GetGlyph(glyph).Code == c)
				glyphs[i] = glyph;
		} else {
			unsigned short first = Font->GetLastAscii();
			unsigned short last = Font->GetNumGlyphs() - 1;
			if (Font->GetGlyph(first).Code <= c && Font->GetGlyph(last).Code >= c) {
				while (first <= last) {
					unsigned short middle = first + ((last - first) >> 1);
					if (Font->GetGlyph(middle).Code < c) {
						first = middle + 1;
						if (first >= Font->GetNumGlyphs())
							break;
					} else if (Font->GetGlyph(middle).Code > c) {
						last = middle - 1;
						if (last == 0xffff)
							break;
					} else {
						glyphs[i] = middle;
						break;
					}
				}
			}
		}
	}

	int lineLengths[32];
	int lastSpace = -1;
	int numLines = 0;
	float width = 0.499f;
	lineLengths[0] = 0;
	for (int index = 0; index < length; index++) {
		lineLengths[numLines]++;
		if (glyphs[index] < 0) {
			if (message[index] == '\n') {
				numLines++;
				lineLengths[numLines] = 0;
				lastSpace = -1;
				width = 0.499f;
			} else if (message[index] == ' ') {
				width += Font->GetSpaceWidth();
				if (index != nameLength)
					lastSpace = index;
			} else {
				width += Font->GetSpaceWidth();
			}
		} else {
			const txtGlyph &glyph = Font->GetGlyph(glyphs[index]);
			float glyphWidth = glyph.Width * zoom;
			if (width * zoom + glyphWidth >= maxWidth) {
				if (lastSpace >= 0) {
					lineLengths[numLines] -= index - lastSpace;
					index = lastSpace;
				} else {
					lineLengths[numLines]--;
					index--;
					Warningf("mcFeChatListMenu::AddItem - not enough room for word wrapping");
				}
				numLines++;
				lineLengths[numLines] = 0;
				lastSpace = -1;
				width = 0.499f;
			} else {
				width += glyph.Spacing + Font->GetSpacing() + glyph.Width;
			}
		}
	}
	numLines++;

	if (numLines + LineCount > MaxLines) {
		int removed = numLines + LineCount - MaxLines;
		for (i = 0; i < MaxLines - removed; i++) {
			LinePlayers[i] = LinePlayers[i + removed];
			wcscpy(Lines[i], Lines[i + removed]);
			Displayf("length mLines[%d] = %d", i, wcslen(Lines[i]));
		}
		LineCount -= removed;
	}
	for (i = 0; i < numLines; i++) {
		wcsncpy(Lines[LineCount], line, lineLengths[i]);
		Lines[LineCount][lineLengths[i]] = 0;
		LinePlayers[LineCount] = player & 7;
		LineCount++;
		line += lineLengths[i];
	}
	Displayf("# of lines: %d", LineCount);
}

// 0x00422B60
void mcFeChatListMenu::GetItemColor(Vector4 &color, int row, int cursorRow, int lastCursorRow, float progress, float pulse)
{
	color = LineColors[LinePlayers[row]];
}

// 0x00422BA0
void mcFeChatListMenu::FileIO(datParser &parser)
{
	mcFeListMenu::FileIO(parser);
	for (int i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		char name[100];
		formatf(name, sizeof(name), "LineColor%d", i);
		parser.AddValue(name, &LineColors[i]);
	}
}
