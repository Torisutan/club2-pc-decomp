#include "mcgame/checkpoint.h"

#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/draw.h"
#include "gfx/model.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/shader.h"
#include "gfx/texture.h"
#include "mceffects/mcshadow.h"
#include "mcgame/mcdata.h"
#include "mcgame/racemgr.h"
#include "ph/intersection.h"
#include "ph/level.h"

// What turns over a checkpoint or a goal.
enum { ICON_ARROW, ICON_ARROWS, ICON_CHECKER, ICON_FLAG, ICON_BOMB, NumIcons };

static const char *LookNames[mcCP::NumKinds] = { "cp", "activecp", "finalcp", "unorderedcp", "ctfpickupcp", "ctfdropoffcp" };

static gfxModel *IconModels[NumIcons];
static mcCP *Looks[mcCP::NumKinds];
static gfxModel *LightModel;
static gfxModel *SmokeModel;
static gfxTexture *NoiseTexture;
static int NumDiscVertices;
static bool AlwaysDraw;                                  // the hidden ones too, for -alwaysdrawcp
static mcShadowModel IconShadows[NumIcons];
static gfxMaterial LightMaterials[mcCP::NumKinds];
static gfxMaterial IconMaterials[mcCP::NumKinds];
static gfxMaterial SmokeMaterials[mcCP::NumKinds];
static Vector3 DiscVertices[32];

// 0x00492020
void FreeCheckpointModels()
{
	for (int i = 0; i < NumIcons; i++)
		gfxReleaseModel(IconModels[i]);
	IconShadows[ICON_ARROW].Free();
	IconShadows[ICON_ARROWS].Free();
	IconShadows[ICON_FLAG].Free();
	IconShadows[ICON_CHECKER].Free();
	IconShadows[ICON_BOMB].Free();
	if (LightModel)
		gfxReleaseModel(LightModel);
	if (SmokeModel)
		gfxReleaseModel(SmokeModel);
	gfxReleaseTexture(NoiseTexture);
	for (int j = 0; j < mcCP::NumKinds; j++) {
		if (Looks[j])
			delete Looks[j];
	}
}

// 0x005C3560
mcCheckpointMarker::~mcCheckpointMarker()
{
}

// 0x004920C0
void mcCheckpointMarker::Reset()
{
	for (int i = 0; i < 8; i++) {
		int type = RACEMGR->Race->Type;
		if (type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL ||
			type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL || type == mcRaceConfig::TYPE_LOSE_COPS) {
			if (Next)
				SetState(i, STATE_APPEARING);
			else
				SetState(i, STATE_HIT);
		} else
			SetState(i, STATE_HIT);
	}
	Look = Looks[mcCP::NORMAL];
}

// 0x00492120
void mcCheckpointMarker::UpdateStates()
{
	for (int i = 0; i < 8; i++) {
		switch (State[i]) {
		case STATE_HIT:
			SetState(i, STATE_HIDDEN);
			break;
		case STATE_APPEARING:
			StateTime[i] += datTimeManager::GetSeconds() * 0.5f;
			if (StateTime[i] >= 1.0f)
				SetState(i, STATE_SHOWN);
			break;
		}
	}
}

// 0x00492180
void mcCheckpointMarker::Update()
{
	UpdateStates();
}

// 0x00492190
float mcCheckpointMarker::GetVisibility(int player)
{
	switch (State[player]) {
	case STATE_HIT:
		return 1.0f - StateTime[player];
	case STATE_APPEARING:
		return StateTime[player];
	default:
		return 1.0f;
	}
}

// 0x004921D0
bool mcCheckpointMarker::IsNext(int player)
{
	int checkpoint = RACEMGR->Race->Players[player].Checkpoint;
	if (checkpoint != -1 && &RACEMGR->Race->Checkpoints[checkpoint].Marker == this)
		return true;
	return false;
}

// 0x00492210
mcCP *mcCheckpointMarker::ChooseLook(int player)
{
	mcRaceBase *race = RACEMGR->Race;
	int type = race->Type;
	if (State[player] == STATE_HIT)
		return Look;
	if (Checkpoint == &race->Checkpoints[race->NumCheckpoints - 1] && race->Players[player].LapsLeft <= 1) {
		Look = Looks[mcCP::FINAL];
		LookIndex = mcCP::FINAL;
	} else if (type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL || type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL) {
		Look = Looks[mcCP::UNORDERED];
		LookIndex = mcCP::UNORDERED;
	} else {
		Look = Looks[mcCP::NORMAL];
		LookIndex = mcCP::NORMAL;
		int next = RACEMGR->Race->Players[player].Checkpoint;
		if (next != -1 && &RACEMGR->Race->Checkpoints[next].Marker == this) {
			Look = Looks[mcCP::ACTIVE];
			LookIndex = mcCP::ACTIVE;
		}
	}
	return Look;
}

// 0x00493290
void FUN_00493290()
{
	gfxRenderState::SetTexture(0);
	gfxCompare compare = gfxRenderState::GetAlphaCompare();
	gfxRenderState::SetAlphaCompare(gfxCompareAlways);
	gfxRenderState::SetColorWrite(false, true);
	gfxDrawRect(0, 0, gfxPipeline::m_iWidth, gfxPipeline::m_iHeight, 0, 0, 0, 0, 0, 0, 0, 0.0f);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetAlphaCompare(compare);
}

// 0x00494910
mcCP::mcCP()
{
	m_lineStartColor.Set(0.15f, 0.95f, 0.9f, 1.0f);
	m_lineEndColor.Set(0.0f, 0.0f, 0.0f, 0.0f);
	m_lightColor.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_smoke1Color.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_smoke2Color.Set(0.15f, 0.95f, 0.9f, 0.15f);
	m_lightColor.Scale(0.125f);
	m_lightColor.w = 1.0f;
	m_smoke1Color.Scale(0.125f);
	m_smoke2Color.Scale(0.125f);
	m_innerDiscColor1.Set(0.15f, 0.95f, 0.9f, 0.25f);
	m_innerDiscColor2.Set(0.15f, 0.95f, 0.9f, 0.25f);
	m_outerDiscColor1.Set(m_innerDiscColor1);
	m_outerDiscColor2.Set(m_innerDiscColor1);
	m_outerDiscColor2.w = 0.0f;
	m_smokeRate = 0.02f;
	m_iconScale = 7.0f;
	m_iconHeight = 10.0f;
	m_iconColor.Set(0.15f, 0.95f, 0.9f, 1.0f);
	Unknown0C = 0;
}

// 0x00494AD0
const char *mcCP::GetDirName()
{
	return "tune/checkpoint";
}

// 0x00494AE0
const char *mcCP::GetClassName()
{
	return "mcCP";
}

// 0x00494B20
void mcCP::FileIO(datParser &parser)
{
	parser.AddValue("m_lineStartColor", &m_lineStartColor);
	parser.AddValue("m_lineEndColor", &m_lineEndColor);
	parser.AddValue("m_lightColor", &m_lightColor);
	parser.AddValue("m_iconColor", &m_iconColor);
	parser.AddValue("m_innerDiscColor1", &m_innerDiscColor1);
	parser.AddValue("m_innerDiscColor2", &m_innerDiscColor2);
	parser.AddValue("m_outerDiscColor1", &m_outerDiscColor1);
	parser.AddValue("m_outerDiscColor2", &m_outerDiscColor2);
	parser.AddValue("m_smoke1Color", &m_smoke1Color);
	parser.AddValue("m_smoke2Color", &m_smoke2Color);
	parser.AddValue("m_smokeRate", &m_smokeRate);
	parser.AddValue("m_iconScale", &m_iconScale);
	parser.AddValue("m_iconHeight", &m_iconHeight);
}

// 0x00494C60
mcCheckpointMarker::mcCheckpointMarker()
{
	Matrix.Identity();
	Next = 0;
	Reset();
	Look = Looks[mcCP::NORMAL];
	for (int i = 0; i < 8; i++)
		SetState(i, STATE_HIDDEN);
	Checkpoint = 0;
	Next = 0;
	LookIndex = mcCP::NORMAL;
	LightRadius = 5.0f;
	LightHeight = 300.0f;
}

// 0x00494CE0
void LoadCheckpointModels()
{
	IconModels[ICON_ARROW] = gfxGetModel("model", "hud_arrow_01x_h", 0, 0x112);
	IconModels[ICON_ARROWS] = gfxGetModel("model", "arrow4", 0, 0x112);
	IconModels[ICON_FLAG] = gfxGetModel("model", "checkpoint_flag", 0, 0x112);
	IconModels[ICON_CHECKER] = gfxGetModel("model", "checker", 0, 0x112);
	IconModels[ICON_BOMB] = gfxGetModel("model", "bomb_icon", 0, 0x112);
	IconShadows[ICON_ARROW].Load("hud_arrow_01x_h", false);
	IconShadows[ICON_ARROWS].Load("arrow4_em", false);
	IconShadows[ICON_FLAG].Load("checkpoint_flag_em", false);
	IconShadows[ICON_CHECKER].Load("checker_em", false);
	IconShadows[ICON_BOMB].Load("bomb_icon_em", false);
	LightModel = gfxGetModel("model", "hud_checkpoint_01x_h", 0, 0x112);
	SmokeModel = gfxGetModel("model", "hud_checkpoint_02x_h", 0, 0x112);
	if (LightModel) {
		gfxTexture *texture = LightModel->Shaders[0]->Texture0;
		texture->SetTexEnv(texture->TexEnv | 0x10001);
	}
	NoiseTexture = gfxGetTexture("fx_noise", false, false);
	for (int i = 0; i < mcCP::NumKinds; i++) {
		LightMaterials[i] = gfxMaterial::FlatWhite;
		IconMaterials[i] = gfxMaterial::FlatWhite;
		SmokeMaterials[i] = gfxMaterial::FlatWhite;
	}
	NumDiscVertices = 32;
	for (int j = 0; j < NumDiscVertices; j++) {
		DiscVertices[j].Set(1.0f, 0.0f, 0.0f);
		DiscVertices[j].RotateY((float)j / (NumDiscVertices - 1) * (2.0f * PI));
	}
	for (int k = 0; k < mcCP::NumKinds; k++) {
		char name[64];
		formatf(name, sizeof(name), "%s_%s", LookNames[k], "losangeles");
#line 301
		Looks[k] = NEW mcCP;
		Looks[k]->SetName(name);
		Looks[k]->SetUnknown08();
		Looks[k]->Load();
	}
	if (datArgParser::Get("alwaysdrawcp"))
		AlwaysDraw = true;
}

// 0x00495040
void mcCheckpointMarker::FindGround()
{
	phSegment segment;
	phIntersection intersection;
	Vector3 start(Matrix.d.x, Matrix.d.y + 1.0f, Matrix.d.z);
	Vector3 end(Matrix.d.x, Matrix.d.y - 1.0f, Matrix.d.z);
	segment.Set(start, end);
	if (PHLEVEL->TestSegment(&segment, &intersection, 0, phLevel::AllTypes)) {
		Ground.b = intersection.Normal;
		Vector3 forward(1.0f, 0.0f, 0.0f);
		Ground.a.Cross(Ground.b, forward);
		Ground.c.Cross(Ground.a, Ground.b);
	} else
		Ground.Identity();
	Ground.d = Matrix.d;
}
