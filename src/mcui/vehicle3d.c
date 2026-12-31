// RenderIcon (0x00458670) is in docs/wip/mcui_vehicle3d.c. match.py cannot tag the constructor of VehicleId
// (0x00457BB0), because it has an implicit copy constructor too, nor the templates of the standard library: their bytes were compared.
#include "mcui/vehicle3d.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/cubemap.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "mcgame/mcdata.h"
#include "mcui/asyncio.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "ui/master.h"
#include "ui/string.h"

#include <algorithm>

gfxTexture *mcUiVehicle3d::DepthTarget;		// 0x00695848
gfxCubeMap *mcUiVehicle3d::CubeMap;			// 0x0069584C
bool mcUiVehicle3d::Unknown00695850;		// 0x00695850
gfxTexture *mcUiVehicle3d::ColorTarget;		// 0x00695854
int mcUiVehicle3d::InstanceCount;			// 0x00695858

// 0x004573D0
void mcUiVehicle3d::Hide()
{
	mcUiIconBase::Hide();
	float time = datTimeManager::GetElapsedTime();
	if (Last >= 0)
		LastFadeStart = time - (1.0f - LastAlpha) * DisplayTypes[Vehicles[Last].DisplayTypeIdx].ExitFadeOutDuration;
	if (Current >= 0)
		ExitFadeStart = time - (1.0f - Alpha) * DisplayTypes[Vehicles[Current].DisplayTypeIdx].ExitFadeOutDuration;
	Voice->Stop();
	Alpha = 0.0f;
}

// 0x00457450
bool mcUiVehicle3d::Unknown43()
{
	return IsActive() || Unknown48 == true;
}

// 0x00457470
bool mcUiVehicle3d::IsCurrentLoaded()
{
	return Current >= 0 && mcUiAsyncIo::Instance->IsVehicleLoaded(Vehicles[Current].Picture);
}

// 0x004574A0
int mcUiVehicle3d::GetColorCount()
{
	if (Current >= 0 && IsCurrentLoaded())
		return mcUiAsyncIo::Instance->GetColorCount(Vehicles[Current].Picture);
	return 0;
}

// Goes round in the range. The name is ours.
inline int Wrap(int a, int low, int high)
{
	if (high == low)
		return low;
	if (high < low)
		return a;
	return (a - low) % (high - low + 1) + (a < low ? high + 1 : low);
}

// 0x004574E0
int mcUiVehicle3d::SetColor(int color)
{
	color = Wrap(color, 0, GetColorCount() - 1);
	if (color < 0)
		color = 0;
	Color = color;
	return color;
}

// 0x00457530
void mcUiVehicle3d::SetAmbientLight(const Vector4 &color, int displayType)
{
	DisplayTypes[displayType].AmbientLight = color;
}

// 0x00457560
void mcUiVehicle3d::SetLightColor(int light, const Vector4 &color, int displayType)
{
	DisplayTypes[displayType].Lights[light].DiffuseColor = color;
}

// 0x004575A0
void mcUiVehicle3d::SetSmokeColor(const Vector4 &color, int displayType)
{
	DisplayTypes[displayType].SmokeColor = color;
}

// 0x004575D0
void mcUiVehicle3d::Update()
{
	mcUiIconBase::Update();
}

// 0x004575E0
void mcUiVehicle3d::Draw()
{
	if (IsActive() && Unknown48) {
		mcUiIconBase::Draw();
		DrawIcons(&DisplayTypes[Vehicles[Last].DisplayTypeIdx], &DisplayTypes[Vehicles[Current].DisplayTypeIdx]);
	}
}

// 0x00457630
bool mcUiVehicle3d::IsLoaded(int icon, bool current)
{
	VehicleId &vehicle = Vehicles[icon];
	return mcUiAsyncIo::Instance->GetVehicle(vehicle.Picture, current ? Color : LastColor) != 0;
}

// 0x004576E0
void mcUiVehicle3d::PlayIconSound()
{
	Voice->Stop();
	char name[64];
	formatf(name, sizeof(name), "Stream:frontend\\%s", CarNames[Vehicles[Current].Picture]);
	Voice->SetSound(name);
	Voice->Play();
}

// 0x00457740
int mcUiVehicle3d::AddDisplayType(const char *name)
{
	formatf(DisplayTypes[DisplayTypeCount].Name, sizeof(DisplayTypes[DisplayTypeCount].Name), "%s", name);
	DisplayTypeCount++;
	return DisplayTypeCount - 1;
}

// 0x00457790
void mcUiVehicle3d::AddVehicle(int pictures, const char *name, int displayType, int vehicle)
{
	Vehicles[VehicleCount].Pictures = pictures;
	Vehicles[VehicleCount].Picture = vehicle;
	Vehicles[VehicleCount].DisplayTypeIdx = displayType;
	Vehicles[VehicleCount].Name = name;
	VehicleCount++;
}

// 0x004577F0
static bool IsLess(const mcUiVehicle3d::VehicleId &a, const mcUiVehicle3d::VehicleId &b)
{
	if (a.Pictures != b.Pictures)
		return a.Pictures < b.Pictures;
	return a.Picture < b.Picture;
}

// Merged by LINK with one of bigicons.c at 0x00465F60.
static bool IsLessPictures(const mcUiVehicle3d::VehicleId &a, const mcUiVehicle3d::VehicleId &b)
{
	return a.Pictures < b.Pictures;
}

// 0x00457820
void mcUiVehicle3d::FileIO(datParser &parser)
{
	char prefix[40];
	if (IsTuned())
		prefix[0] = 0;
	else
		formatf(prefix, sizeof(prefix), "%s.", Name->Get());
	mcUiIconBase::FileIO(parser);
	char key[160];
	formatf(key, sizeof(key), "%sDefaultSpin", prefix);
	parser.AddValue(key, &DefaultSpin);
	int i;
	for (i = 0; i < DisplayTypeCount; i++)
		DisplayTypes[i].FileIO(parser, prefix, DisplayTypes[i].Name, Unknown78);
	for (i = 0; i < VehicleCount; i++)
		Vehicles[i].FileIO(parser, prefix);
}

// 0x00457920
void mcUiVehicle3d::DisplayType::FileIO(datParser &parser, const char *prefix, const char *name, bool colors)
{
	mcUiIconBase::DisplayType::FileIO(parser, prefix, name, colors);
	char key[160];
	formatf(key, sizeof(key), "%sdt.%s.Width", prefix, name);
	parser.AddValue(key, &Width);
	formatf(key, sizeof(key), "%sdt.%s.FovY", prefix, name);
	parser.AddValue(key, &FovY);
	formatf(key, sizeof(key), "%sdt.%s.NearClip", prefix, name);
	parser.AddValue(key, &NearClip);
	formatf(key, sizeof(key), "%sdt.%s.FarClip", prefix, name);
	parser.AddValue(key, &FarClip);
	formatf(key, sizeof(key), "%sdt.%s.AngleY", prefix, name);
	parser.AddValue(key, &AngleY);
	formatf(key, sizeof(key), "%sdt.%s.OffsetX", prefix, name);
	parser.AddValue(key, &OffsetX);
	formatf(key, sizeof(key), "%sdt.%s.OffsetY", prefix, name);
	parser.AddValue(key, &OffsetY);
	formatf(key, sizeof(key), "%sdt.%s.mEnvironmentMapIntensity", prefix, name);
	parser.AddValue(key, &mEnvironmentMapIntensity);
	if (colors) {
		formatf(key, sizeof(key), "%sdt.%s.AmbientLight", prefix, name);
		parser.AddValue(key, &AmbientLight);
	}
	for (int i = 0; i < LightCount; i++) {
		formatf(key, sizeof(key), "%sdt.%s.Light%d.Direction", prefix, name, i);
		parser.AddValue(key, &Lights[i].Direction);
		if (colors) {
			formatf(key, sizeof(key), "%sdt.%s.Light%d.DiffuseColor", prefix, name, i);
			parser.AddValue(key, &Lights[i].DiffuseColor);
		}
	}
}

mcUiVehicle3d::VehicleId::VehicleId()
{
	Name = 0;
	ViewerHeight = 2.0f;
	LookAtHeight = 0.0f;
	ViewerDistance = 5.0f;
}

// 0x00457BE0
mcUiVehicle3d::VehicleId::~VehicleId()
{
}

// 0x00457BF0
void mcUiVehicle3d::VehicleId::FileIO(datParser &parser, const char *prefix)
{
	char key[160];
	formatf(key, sizeof(key), "%sid.%s.ViewerHeight", prefix, Name);
	parser.AddValue(key, &ViewerHeight);
	formatf(key, sizeof(key), "%sid.%s.LookAtHeight", prefix, Name);
	parser.AddValue(key, &LookAtHeight);
	formatf(key, sizeof(key), "%sid.%s.ViewerDistance", prefix, Name);
	parser.AddValue(key, &ViewerDistance);
	formatf(key, sizeof(key), "%sid.%s.DisplayTypeIdx", prefix, Name);
	parser.AddValue(key, &DisplayTypeIdx);
}

// 0x00457CE0
mcUiVehicle3d::~mcUiVehicle3d()
{
	if (Viewport)
		Viewport->Release();
	if (ReflectionMap)
		gfxReleaseTexture(ReflectionMap);
	if (ColorTarget && InstanceCount == 1) {
		gfxReleaseTexture(ColorTarget);
		ColorTarget = 0;
	}
	if (DepthTarget) {
		gfxReleaseTexture(DepthTarget);
		DepthTarget = 0;
	}
	if (CubeMap) {
		delete CubeMap;
		CubeMap = 0;
	}
	delete Voice;
	BANKMGR->Unload("fesequence");
	InstanceCount--;
}

// 0x00457DF0
float mcUiVehicle3d::TurnBy(float angle)
{
	return angle;
}

// 0x00457E00
void mcUiVehicle3d::Show()
{
	mcUiIconBase::Show();
	Select(FlowControl->CurrentGroup, FlowControl->CurrentGroup->GetSelectedItem().Option, true);
}

// 0x00457E50
mcUiVehicle3d::DisplayType::DisplayType() : Width(gfxPipeline::m_iWidth), FovY(40.0f), NearClip(1.0f), FarClip(100.0f), AngleY(0.0f),
	AmbientLight(0.5f, 0.5f, 0.5f, 1.0f), OffsetX(0.0f), OffsetY(0.0f), mEnvironmentMapIntensity(1.0f), SmokeColor(1.0f, 1.0f, 1.0f, 1.0f)
{
	Lights[0].Direction.Set(-1.0f, -1.0f, 0.0f);
	Lights[0].DiffuseColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
	Lights[1].Direction.Set(-1.0f, -1.0f, 0.0f);
	Lights[1].DiffuseColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
	Lights[2].Direction.Set(-1.0f, -1.0f, 0.0f);
	Lights[2].DiffuseColor.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

// 0x004581A0
mcUiVehicle3d::mcUiVehicle3d(const char *name, int priority) : mcUiIconBase(name, priority), DisplayTypeCount(0)
{
	VehicleCount = 0;
	Viewport = 0;
	ReflectionMap = 0;
	Angle = 0.0f;
	LastAngle = 0.0f;
	Color = 0;
	LastColor = 0;
	DefaultSpin = -0.01f;
	SmokeName = 0;
	Voice = 0;
	VoiceBank = 0;
	InstanceCount++;
	Viewport = gfxPipeline::CreateViewport();
	Viewport->Perspective(40.0f, 0.0f, 1.0f, 50.0f);
	ReflectionMap = gfxGetTexture("ui_reflectionmap", true, false);
	if (!ColorTarget) {
		ColorTarget = gfxCreateRenderTarget(512, 512, 5, 0);
		ColorTarget->SetTexEnv(ColorTarget->TexEnv | 0x40000);
	}
	if (!DepthTarget)
		DepthTarget = gfxCreateRenderTarget(512, 512, 0x14, 0);
	if (!CubeMap) {
#line 84
		CubeMap = NEW gfxCubeMap;
		CubeMap->Init(128, 0.01f, 1000.0f);
		Unknown00695850 = false;
	}
	VoiceBank = BANKMGR->Add("fesequence", sndBank::Streams);
	for (int i = 0; i < mcUiAsyncIo::VehicleCount; i++) {
		char stream[64];
		formatf(stream, sizeof(stream), "frontend\\%s", CarNames[i]);
		VoiceBank->AddStream(stream, false);
	}
#line 100
	Voice = NEW sndControl;
	Voice->SetGroup(AUDIOMGR->PauseGroup);
	Voice->SetVolume(0.3f);
}

// 0x004594B0
void mcUiVehicle3d::Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start)
{
	VehicleId key;
	float time = datTimeManager::GetElapsedTime();
	int last = Current;
	if (!option->Disabled) {
		int picture = option->Picture;
		key.Pictures = group->Pictures;
		key.Picture = picture;
		std::pair<VehicleId *, VehicleId *> range = std::equal_range(Vehicles, Vehicles + VehicleCount, key, IsLessPictures);
		if (range.first == range.second) {
			Current = -1;
		} else {
			VehicleId *found = std::lower_bound(range.first, range.second, key, IsLess);
			if (found == range.second || found->Picture != picture) {
				picture = -1;
				key.Picture = picture;
				found = std::lower_bound(range.first, range.second, key, IsLess);
				if (found == range.second || found->Picture != picture)
					Current = -1;
				else
					Current = found - Vehicles;
			} else {
				Current = found - Vehicles;
			}
		}
	} else {
		Current = -1;
	}
	if (last != Current) {
		if (Last < 0 || LastAlpha < Alpha) {
			Last = last;
			LastAngle = Angle;
			LastColor = Color;
			if (last >= 0)
				LastFadeStart = time - (1.0f - Alpha) * DisplayTypes[Vehicles[last].DisplayTypeIdx].FadeOutDuration;
		}
		if (Current >= 0) {
			DisplayType &type = DisplayTypes[Vehicles[Current].DisplayTypeIdx];
			SelectTime = time;
			if (start)
				SelectTime = time + type.StartFadeInDelay;
			Angle = type.AngleY;
			Color = 0;
		}
	}
}

// 0x00459D40
void mcUiVehicle3d::PrepareForUsage()
{
	Displayf("mcUiVehicle3d::PrepareForUsage: number of 3d icons: %d", VehicleCount);
	std::sort(Vehicles, Vehicles + VehicleCount, IsLess);
}
