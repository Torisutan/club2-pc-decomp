// The file name and mcFeHUB::QuitFeToGame are in the exe. The other names are ours, see the header.
#include "mcfe/hub.h"
#include "mcfe/controllerconfig.h"
#include "mcfe/internet.h"
#include "mcfe/mainmenu.h"
#include "mcfe/netcustomsettings.h"
#include "mcfe/raceoptions.h"
#include "core/output.h"
#include "data/args.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "input/mouse.h"
#include "input/pad.h"
#include "mcgame/mcdata.h"
#include "mcgame/netmgr.h"
#include "ui/variable.h"
#include "ui/windowedrendering.h"

int mcFEHub::FilterRaceIndex;
int mcFEHub::FilterTimeOfDay;
int mcFEHub::FilterTeamMode;
int mcFEHub::FilterAllowedCars;
int mcFEHub::LANRole;
char mcFEHub::FilterHostName[16];
bool mcFEHub::HasPassword;
int mcFEHub::FilterRaceHookmen;
int mcFEHub::FilterCity;
int mcFEHub::FilterPowerUpsMode;
int mcFEHub::FilterWeather;
int mcFEHub::FilterRaceType;
int mcFEHub::NetworkType;
int mcFEHub::InternetRole;
bool mcFEHub::Unknown6957AC;
bool KeepConditions;
gfxTexture *mcFEHub::MouseTexture;

// 0x00419E80
void mcFEHub::SetUnknown6957AC(bool value)
{
	Unknown6957AC = value;
}

// 0x00419E90
void mcFEHub::ClearUnknown52()
{
	Unknown52 = false;
}

// 0x00419EA0
void mcFEHub::ResetOptions()
{
	NetworkType = NETWORK_INTERNET;
	InternetRole = mcFeInternet::Initialized ? 3 : 0;
	LANRole = 1;
	HasPassword = false;
	KeepConditions = false;
	FilterCity = -1;
	FilterRaceType = -1;
	FilterRaceHookmen = -1;
	FilterRaceIndex = -1;
	FilterTimeOfDay = -1;
	FilterWeather = -1;
	FilterTeamMode = -1;
	FilterPowerUpsMode = -1;
	FilterAllowedCars = 0;
	FilterHostName[0] = 0;
}

// 0x00419F10
int mcFEHub::FindFreePad(int count)
{
	for (int i = 0; i < count; i++) {
		if (!ioPad::GetPad(i).IsConnected())
			return i;
	}
	return -1;
}

// 0x00419F40
void mcFEHub::SetGameMode()
{
	GameMode = Widgets->ArcadeRaceType->GetInteger() != 4;
}

// 0x00419F60
void mcFEHub::SetOpponents()
{
	mcFEHubWidgets *widgets = Widgets;
	int car1 = widgets->AIVehicle1->GetInteger();
	int car2 = widgets->AIVehicle2->GetInteger();
	int teams = widgets->TeamMode->GetInteger();
	bool network = widgets->MainSelection->GetInteger() == SELECTION_NETWORK;
	int count;
	NextRace.Teams = teams;
	if (!teams)
		count = widgets->NumAIPlayers->GetInteger();
	else
		count = widgets->NumPlayersPerTeam->GetInteger() * 2 - widgets->NumberOfPlayers->GetInteger();
	NextRace.MaxOpponents = count;
	NextRace.NumDrops = widgets->CaptureLimit->GetInteger();
	NextRace.TimeLimit = widgets->TimeLimit->GetInteger();
	NextRace.Unknown02C = widgets->HeavyFlag->GetInteger() != 0;
	if (count <= 1)
		car2 = car1;
	if (!network) {
		int players = NextRace.NumPlayers;
		if (teams == 1) {
			// The cars of the first team, then those of the second.
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i + players < (players + count) / 2 ? car1 : car2);
		} else if (players % 2 == 0) {
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i % 2 == 0 ? car1 : car2);
		} else {
			for (int i = 0; i < count; i++)
				NextRace.FUN_0053ac90(i, i % 2 == 0 ? car2 : car1);
		}
	}
}

// 0x0041A110
void mcFEHub::SetDevOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	NextRace.Unknown164 = widgets->DevPeds->GetInteger() != 0;
	NextRace.Unknown161 = widgets->DevProps->GetInteger() != 0;
	NextRace.Unknown162 = widgets->DevTraffic->GetInteger() != 0;
	NextRace.Unknown163 = widgets->DevAI->GetInteger() != 0;
	NextRace.UseCpvs = widgets->DevCPVs->GetInteger() != 0;
	NextRace.UseResources = widgets->DevResources->GetInteger() != 0;
	NextRace.Unknown167 = widgets->DevMenus->GetInteger() != 0;
	DevPeds = widgets->DevPeds->GetInteger() != 0;
	DevProps = widgets->DevProps->GetInteger() != 0;
	DevTraffic = widgets->DevTraffic->GetInteger() != 0;
	DevAI = widgets->DevAI->GetInteger() != 0;
	DevCpvs = widgets->DevCPVs->GetInteger() != 0;
}

// 0x0041A220
void mcFEHub::HostLanGame()
{
	USES_UNICODE;
	const wchar_t *name = PlayerName;
	if (!wcslen(name)) {
		if (strlen(ProfileName))
			name = UNICODE_COPY(ProfileName);
		else
			name = UNICODE_COPY("LAN Host");
	}
	int maxPlayers = Widgets->NetworkNumberOfPlayers->GetInteger();
	NETMGR->SetPublicIP(0);
	NETMGR->SetRanked(false);
	NETMGR->Host(name, maxPlayers, 0, 0, 0);
	NETMGR->SetPhase(1);
	NETMGR->Unknown2A1 = true;
	LanGameHosted();
}

// 0x0041A300
void mcFEHub::ShowOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	widgets->MainMenu->SelectFromVariables();
	widgets->NetCustomSettings->SelectFromVariables();
	widgets->ControllerConfig->SelectFromVariables();
}

// 0x0041A320
void mcFEHub::ReadOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	NetworkType = widgets->NetworkType->GetInteger();
	InternetRole = widgets->InternetRole->GetInteger();
	LANRole = widgets->LANRole->GetInteger();
	HasPassword = widgets->EntryType->GetInteger() == 2;
	KeepConditions = widgets->IsRaceCustomized->GetInteger() != 0;
	FilterCity = widgets->FilterCity->GetInteger();
	FilterRaceType = widgets->FilterRaceType->GetInteger();
	if (FilterRaceType == mcRaceConfig::TYPE_HOOKMEN)
		FilterRaceIndex = widgets->FilterRaceIndex->GetInteger();
	else
		FilterRaceIndex = -1;
	FilterRaceHookmen = widgets->FilterRaceHookmen->GetInteger();
	FilterTimeOfDay = widgets->FilterTimeOfDay->GetInteger();
	FilterWeather = widgets->FilterWeather->GetInteger();
	FilterTeamMode = widgets->FilterTeamMode->GetInteger();
	FilterPowerUpsMode = widgets->FilterPowerUpsMode->GetInteger();
	FilterAllowedCars = widgets->FilterAllowedCars->GetInteger();
	formatf(FilterHostName, sizeof(FilterHostName), "%s", widgets->FilterHostName->GetString());
}

// 0x0041A450
void mcFEHub::WriteOptions()
{
	mcFEHubWidgets *widgets = Widgets;
	widgets->NetworkType->SetInteger(NetworkType);
	widgets->InternetRole->SetInteger(InternetRole);
	widgets->LANRole->SetInteger(LANRole);
	int entryType = 1;
	if (HasPassword)
		entryType = 2;
	widgets->EntryType->SetInteger(entryType);
	widgets->IsRaceCustomized->SetInteger(KeepConditions);
	widgets->FilterCity->SetInteger(FilterCity);
	widgets->FilterRaceType->SetInteger(FilterRaceType);
	widgets->FilterRaceHookmen->SetInteger(FilterRaceHookmen);
	widgets->FilterRaceIndex->SetInteger(FilterRaceIndex);
	widgets->FilterTimeOfDay->SetInteger(FilterTimeOfDay);
	widgets->FilterWeather->SetInteger(FilterWeather);
	widgets->FilterTeamMode->SetInteger(FilterTeamMode);
	widgets->FilterPowerUpsMode->SetInteger(FilterPowerUpsMode);
	widgets->FilterAllowedCars->SetInteger(FilterAllowedCars);
	widgets->FilterHostName->SetString(FilterHostName);
}

// 0x0041A570
void mcFEHub::UpdateLocks()
{
	Widgets->MainMenu->UpdateLocks();
	Widgets->RaceOptions->UpdateLocks();
}

// 0x0041A590
void mcFEHub::SelectHookman(int city, int race)
{
	int hookman;
	if (mcConfig::FindHookman(city, race, hookman))
		Widgets->RaceHookmen->SetInteger((city << 16) + hookman);
}

// 0x0041A750
bool mcFEHub::IsHost()
{
	mcFEHubWidgets *widgets = Widgets;
	bool host = false;
	if (widgets->MainSelection->GetInteger() == SELECTION_NETWORK) {
		if (widgets->NetworkType->GetInteger() == NETWORK_LAN && widgets->LANRole->GetInteger() == 0)
			host = true;
		if (widgets->NetworkType->GetInteger() == NETWORK_INTERNET && widgets->InternetRole->GetInteger() == 2)
			host = true;
	}
	return host;
}

// 0x0041A7B0
void mcFEHub::SetWindow(uiRef<uiWindowedRendering> window)
{
	int screenWidth = gfxPipeline::m_iWidth;
	int screenHeight = gfxPipeline::m_iHeight;
	int textureWidth, textureHeight;
	int width, height;
	int offset = 0;
	if (datArgParser::Get("hiresui")) {
		textureWidth = 1024;
		textureHeight = 768;
	} else {
		textureWidth = 640;
		textureHeight = 480;
	}
	// As large as it fits with the shape of a television, but with a border if there is room.
	if (screenWidth * 3 < screenHeight * 4) {
		width = screenWidth;
		height = screenWidth * 3 / 4;
	} else {
		height = screenHeight;
		width = screenHeight * 4 / 3;
	}
	if (screenWidth >= 800 && screenHeight >= 600) {
		width = (int)(width * 0.8f);
		height = (int)(height * 0.8f);
		offset = 32;
	}
	window->SetTextureSize(textureWidth, textureHeight);
	window->SetSize(width, height);
	window->SetPosition((screenWidth - width) / 2, (screenHeight - height) / 2 + offset);
}

// 0x0041A990
void mcFEHub::Draw()
{
	gfxPipeline::SetViewport(gfxPipeline::VP);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(true);
	gfxPipeline::Clear(3, 0xff000000, 1.0f, 0);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	Unknown08->DrawIfUpdated();
	if (MouseTexture) {
		gfxRenderState::SetZWriteEnable(false);
		gfxRenderState::SetZCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaCompare(gfxCompareAlways);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetColorWrite(true, false);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetTexture(MouseTexture);
		int x = ioMouse::GetPixelX();
		int y = ioMouse::GetPixelY();
		uiRef<mcFeColors> colors = HUB->GetColors();
		Vector4 color;
		color = colors->GetColor(mcFeColors::CentralMenuNextToCursor, true);
		gfxDrawRect(x, y, x + MouseTexture->Width, y + MouseTexture->Height, 0, MouseTexture->Height, MouseTexture->Width, 0,
			PackColor(color.x, color.y, color.z, 1.0f), 0, 0, 0);
	}
}
