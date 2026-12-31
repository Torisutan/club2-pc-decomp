// The file name is in the exe, next to the allocations. For the other names see the header.
#include "mcfe/networkloginscreen.h"
#include "mcfe/hub.h"
#include "mcfe/internet.h"
#include "mcfe/mainmenu.h"
#include "mcfe/msgbox.h"
#include "mcfe/names.h"
#include "mcfe/usernames.h"
#include "mcgame/mcdata.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/string.h"
#include "ui/base.h"
#include "ui/text.h"

// #line gives an allocation its original line number, which the exe holds.

class mcFeNetworkLoginWidgets : public datRefCount {
public:
	uiRef<uiTranslatedText> LoggingInText;               // +0x08
	uiRef<uiTranslatedText> LoginSucceededText;          // +0x0C
	uiRef<uiTranslatedText> LoggedOutText;               // +0x10
	uiRef<uiTranslatedText> LoginMessageText;            // +0x14
	uiRef<mcFeMsgBox> ErrorBox;                          // +0x18
};

// 0x0043D200
void mcFeNetworkLoginScreen::Show()
{
	LoggingInFade.Hide(true);
	LoginSucceededFade.Hide(true);
	LoggedOutFade.Hide(true);
	LoginMessageFade.Hide(true);
	if (mcFeInternet::Initialized) {
		State = StateLogOut;
	} else {
		State = StateLogIn;
		LoggingInFade.Show();
	}
}

// 0x0043D260
void mcFeNetworkLoginScreen::Hide()
{
	LoggingInFade.Hide(false);
	LoginSucceededFade.Hide(false);
	LoggedOutFade.Hide(false);
	LoginMessageFade.Hide(false);
}

// 0x0043D2A0
bool mcFeNetworkLoginScreen::IsMoving()
{
	bool moving = LoggingInFade.IsMoving();
	moving |= LoginSucceededFade.IsMoving();
	moving |= LoggedOutFade.IsMoving();
	moving |= LoginMessageFade.IsMoving();
	return moving;
}

// The original reads LoginMessageTextColor into the color of another text.
// 0x0043D2E0
void mcFeNetworkLoginScreen::FileIO(datParser &parser)
{
	mcUiGroup::FileIO(parser);
	char name[100];
	formatf(name, sizeof(name), "LoggingInTextColor");
	parser.AddValue(name, &LoggingInTextColor);
	formatf(name, sizeof(name), "LoginSucceededTextColor");
	parser.AddValue(name, &LoginSucceededTextColor);
	formatf(name, sizeof(name), "LoggedOutTextColor");
	parser.AddValue(name, &LoggedOutTextColor);
	formatf(name, sizeof(name), "LoginMessageTextColor");
	parser.AddValue(name, &LoggingInTextColor);
	formatf(name, sizeof(name), "TextShadowColor");
	parser.AddValue(name, &TextShadowColor);
	formatf(name, sizeof(name), "TextScale");
	parser.AddValue(name, &TextScale);
	formatf(name, sizeof(name), "ShadowOffsetX");
	parser.AddValue(name, &ShadowOffsetX);
	formatf(name, sizeof(name), "ShadowOffsetY");
	parser.AddValue(name, &ShadowOffsetY);
	LoggingInTextAnim.FileIO(parser, "LoggingInTextAnim");
	LoginSucceededTextAnim.FileIO(parser, "LoginSucceededTextAnim");
	LoggedOutTextAnim.FileIO(parser, "LoggedOutTextAnim");
	LoginMessageTextAnim.FileIO(parser, "LoginMessageTextAnim");
}

// 0x0043D4A0
mcFeNetworkLoginScreen::mcFeNetworkLoginScreen(const char *name, int priority)
	: mcUiGroup(name, priority, 0),
	State(StateNone),
	LoggingInTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	LoginSucceededTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	LoggedOutTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	LoginMessageTextColor(1.0f, 1.0f, 1.0f, 1.0f),
	TextScale(1.0f),
	ShadowOffsetX(3),
	ShadowOffsetY(3),
	LoggingInFade(&LoggingInTextAnim),
	LoginSucceededFade(&LoginSucceededTextAnim),
	LoggedOutFade(&LoggedOutTextAnim),
	LoginMessageFade(&LoginMessageTextAnim)
{
}

// 0x0043D620
void mcFeNetworkLoginScreen::HandleEvent(const uiRef<uiWidget> &sender, unsigned int event, const datRef<uiEventData> &data)
{
	if (State == StateFailed && event == mcFeMsgBoxClosed) {
		Input->SetActive(true);
		HUB->Back();
	}
}

// 0x0043D650
mcFeNetworkLoginScreen::~mcFeNetworkLoginScreen()
{
	Items.Release();
}

// 0x0043D680, the same code as in mcFeNetErrorMessage
void mcFeNetworkLoginScreen::DeleteWidgets()
{
	Items = 0;
	mcUiGroup::DeleteWidgets();
}

// 0x0043D710
void mcFeNetworkLoginScreen::ShowLoggedIn()
{
	State = StateLoggedIn;
	mcFEHub *hub = HUB;
	uiRef<mcFeMainMenu> menu = static_cast<mcFeMainMenu *>((uiWidget *)uiBase::Get()->Find(mcFeNames::MainMenu, "mcFeMainMenu"));
	menu->SelectAfterLogin();
	hub->RemoveScreen(mcFEHub::ScreenUserNames);
	LoggingInFade.Hide(false);
	LoginSucceededFade.Show(false);
	mcFEHub::SetUnknown6957AC(true);
}

// 0x0043D7D0
void mcFeNetworkLoginScreen::CreateWidgets()
{
	char name[80];
#line 55
	mcFeNetworkLoginWidgets *items = Items = NEW mcFeNetworkLoginWidgets;
	mcUiGroup::CreateWidgets();
	formatf(name, sizeof(name), "LoggingInText");
#line 60
	items->LoggingInText = NEW uiTranslatedText(name, "LOGIN_LoggingIn", 0, 0, 0, 0);
	formatf(name, sizeof(name), "LoginSucceededText");
#line 63
	items->LoginSucceededText = NEW uiTranslatedText(name, "LOGIN_LoginSucceeded", 0, 0, 0, 0);
	formatf(name, sizeof(name), "LoggedOutText");
#line 66
	items->LoggedOutText = NEW uiTranslatedText(name, "LOGIN_LoggedOut", 0, 0, 0, 0);
	formatf(name, sizeof(name), "LoginMessageText");
#line 69
	items->LoginMessageText = NEW uiTranslatedText(name, "LOGIN_LoginMessage", 0, 0, 0, 0);
#line 71
	items->ErrorBox = NEW mcFeMsgBox("LoginError", -100);
	items->ErrorBox->AddReceiver(this, mcFeMsgBoxClosed, &uiWidget::ReceiveEvent);
}
