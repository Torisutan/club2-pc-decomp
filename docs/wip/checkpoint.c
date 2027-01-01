// Belongs in src/mcgame/checkpoint.c, after FUN_00493290.
#include "gfx/color.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "data/random.h"
#include "gfx/viewport.h"
#include "vector/mathutil.h"

static float MarkerSmoke;                                // the same for the checkpoints

static bool MarkerSmokeRises = true;

// mcCheckpointMarker::Draw: 57 lines of 1,407 differ (29 without stack offsets and labels), the frame is right. First difference: the choice between the
// two LookAt calls. The exe keeps the call of the first branch and has the block for !Next behind the next jump; in the same way the block for
// !unordered stands behind the block of the other icons. Here both stand where the source has them. With if (!unordered) ... else 36 lines differ, but
// that jump is the wrong way round. Tried: a switch over icon with and without default, the conditional operator, a reference to the target, the time in
// a local, both Rotate branches written out twice. The other difference: the exe jumps into the loop over the edges, past padding. About 25 variants.
// NumDiscVertices has to be global here and not static: with static the compiler unrolls both loops over the disc, the exe does not.
// 0x004932F0
void mcCheckpointMarker::Draw(int player)
{
	if (!ShowCheckpoints)
		return;
	gfxRenderState::SetColorWrite(true, true);
	int type = RACEMGR->Race->Type;
	bool unordered = type == mcRaceConfig::TYPE_UNORDERED || type == mcRaceConfig::TYPE_UNORDERED_TIME_LOCAL ||
		type == mcRaceConfig::TYPE_UNORDERED_TIME_GLOBAL;
	if (State[player] == STATE_HIDDEN) {
		if (type == mcRaceConfig::TYPE_LOSE_COPS)
			SetState(player, STATE_APPEARING);
		if (IsNext(player)) {
			if (RACEMGR->Race->Players[player].LapsLeft > 0)
				SetState(player, STATE_APPEARING);
		} else if (unordered && !Next && RACEMGR->Race->Players[player].Checkpoints == RACEMGR->Race->NumCheckpoints - 1 &&
			RACEMGR->Race->Players[player].LapsLeft <= 1)
			SetState(player, STATE_APPEARING);
	}
	if (!AlwaysDraw && State[player] == STATE_HIDDEN)
		return;

	if (LightModel) {
		float height, radius;
		if (Checkpoint) {
			height = Checkpoint->Height;
			radius = Checkpoint->Radius;
		} else {
			height = LightHeight;
			radius = LightRadius;
		}
		Vector4 bottom(Matrix.d.x, Matrix.d.y, Matrix.d.z, radius);
		Vector4 top(Matrix.d.x, GetVisibility(player) * height * 0.5f + Matrix.d.y, Matrix.d.z, radius);
		if (gfxPipeline::m_Viewport->IsCapsuleCulled(bottom, top))
			return;
	}

	const Vector3 &position = Matrix.d;
	const Vector4 &eye = gfxRenderState::GetCamera().d;
	float dx = position.x - eye.x;
	float dy = position.y - eye.y;
	float dz = position.z - eye.z;
	float dist2 = dx * dx + dy * dy + dz * dz;
	float fade;
	if (dist2 > 750.0f * 750.0f)
		fade = 0.0f;
	else if (dist2 > 700.0f * 700.0f)
		fade = 1.0f - (dist2 - 700.0f * 700.0f) / (750.0f * 750.0f - 700.0f * 700.0f);
	else
		fade = 1.0f;

	gfxRenderState::Default();
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetWorld(Matrix);
	ChooseLook(player);
	mcCP *look = Look;
	if (Checkpoint) {
		SetLightHeight(Checkpoint->Height);
		SetLightRadius(Checkpoint->Unknown100);
	}

	if (MarkerSmokeRises)
		MarkerSmoke += datTimeManager::GetSeconds() * look->m_smokeRate;
	else
		MarkerSmoke -= datTimeManager::GetSeconds() * look->m_smokeRate;
	if (MarkerSmoke > 2.0f)
		MarkerSmokeRises = !MarkerSmokeRises;
	else if (MarkerSmoke <= 0.0f)
		MarkerSmokeRises = !MarkerSmokeRises;

	if (LightModel) {
		LightMaterials[LookIndex].Diffuse = look->m_lightColor;
		gfxRenderState::SetMaterial(&LightMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(look->m_lightColor));
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		Matrix34 matrix;
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.d = Matrix.d;
		matrix.c = camera - Matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
		matrix.Scale(LightRadius, GetVisibility(player) * LightHeight * 0.5f, LightRadius);
		gfxRenderState::SetWorld(matrix);
		LightModel->Draw(LightModel->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);

		matrix.Scale(1.0f, 0.5f, 1.0f);
		gfxRenderState::SetWorld(matrix);
		gfxRenderState::SetTexTransform(0, 2, false, 0, 0);
		float visibility = GetVisibility(player);
		if (visibility < 0.1f)
			visibility = 0.1f;
		Vector4 color = look->m_smoke1Color;
		SmokeMaterials[LookIndex].Diffuse = color;
		color.Scale(visibility);
		gfxRenderState::SetMaterial(&SmokeMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(color));
		Matrix44 smoke;
		smoke.Identity();
		smoke.c.x = MarkerSmoke;
		smoke.b.Scale(GetVisibility(player) * LightHeight * 0.025f);
		gfxRenderState::SetTexMatrix(0, smoke);
		if (SmokeModel)
			SmokeModel->Draw(SmokeModel->Shaders, 1);
		smoke.c.x *= -1.0f;
		gfxRenderState::SetTexMatrix(0, smoke);
		gfxRenderState::SetMaterial(&SmokeMaterials[LookIndex]);
		color = look->m_smoke2Color;
		color.Scale(visibility);
		SmokeMaterials[LookIndex].Diffuse = look->m_smoke2Color;
		gfxRenderState::SetColor(PackColor(color));
		if (SmokeModel)
			SmokeModel->Draw(SmokeModel->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);
		gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	}

	int icon = ICON_ARROW;
	mcRaceBase *race = RACEMGR->Race;
	if (race->Players[player].Checkpoints == race->NumCheckpoints - 1 && race->Players[player].LapsLeft <= 1 && !Next)
		icon = ICON_CHECKER;
	else if (unordered)
		icon = ICON_ARROW;
	Matrix34 matrix;
	matrix = Matrix;
	if (Checkpoint) {
		float arrowHeight = Checkpoint->ArrowHeight;
		matrix.d.y += arrowHeight;
	}
	if (icon == ICON_ARROW) {
		if (Next)
			matrix.LookAt(Next->Matrix.d);
		else
			matrix.LookAt(RACEMGR->Race->Checkpoints[0].Marker.Matrix.d);
		if (unordered) {
			matrix.Rotate(matrix.b, datTimeManager::GetElapsedTime() * -6.0f);
			matrix.Rotate(matrix.c, datTimeManager::GetElapsedTime() * -4.0f);
		} else
			matrix.Rotate(matrix.c, datTimeManager::GetElapsedTime() * -1.0f);
	} else {
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.c = camera - matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
	}
	if (Checkpoint && Checkpoint->ArrowScale)
		matrix.Scale(look->m_iconScale * 0.5f);
	else
		matrix.Scale(look->m_iconScale);
	IconShadows[icon].SetMatrix(matrix);

	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	IconShadows[icon].FindOutline((const Vector3 &)gfxRenderState::GetCamera().d);
	if (fade > 0.0f && IconShadows[icon].NumOutlineEdges) {
		vglBegin(gfxLines, IconShadows[icon].NumOutlineEdges * 2);
		unsigned int startColor = PackColor(look->m_lineStartColor.x, look->m_lineStartColor.y, look->m_lineStartColor.z, look->m_lineStartColor.w * fade);
		unsigned int endColor = PackColor(look->m_lineEndColor.x, look->m_lineEndColor.y, look->m_lineEndColor.z, look->m_lineEndColor.w * fade);
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				float t = (float)i / IconShadows[icon].NumEdges;
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				start.Dot(IconShadows[icon].Matrix);
				end.Dot(IconShadows[icon].Matrix);
				Vector3 point;
				point.Lerp(LocalRandom.frand(), start, end);
				vglColor(startColor);
				vglTexCoord2f(0.0f, t);
				vgl_VERTEX_VCT1(Matrix.d);
				vglColor(endColor);
				vglTexCoord2f(1.0f, t);
				vgl_VERTEX_VCT1(point);
			}
		}
		vglEnd();
		vglBegin(gfxTriangles, IconShadows[icon].NumOutlineEdges * 3);
		for (i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				float light = (LocalRandom.frand() * 0.25f + 0.25f) * fade;
				start.Dot(IconShadows[icon].Matrix);
				end.Dot(IconShadows[icon].Matrix);
				vglTexCoord2f(MarkerSmoke, 0.0f);
				vglColor3f(light * look->m_lineStartColor.x, light * look->m_lineStartColor.y, light * look->m_lineStartColor.z);
				vgl_VERTEX_VCT1(Matrix.d);
				vglTexCoord2f(MarkerSmoke, 1.0f);
				vglColor3f(light * look->m_lineEndColor.x, light * look->m_lineEndColor.y, light * look->m_lineEndColor.z);
				vgl_VERTEX_VCT1(start);
				vglTexCoord2f(MarkerSmoke + 1.0f, 1.0f);
				vgl_VERTEX_VCT1(end);
			}
		}
		vglEnd();
	}

	if (icon == ICON_CHECKER)
		gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	else
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	float alpha = Clamp(look->m_iconColor.w, 0.0f, 1.0f);
	if (!Next)
		alpha = 1.0f;
	alpha *= fade;
	if (alpha > 0.0f) {
		IconMaterials[LookIndex].Diffuse.Set(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z, 1.0f);
		Matrix44 noise;
		noise.Identity();
		noise.c.Set(0.0f, fmodf(datTimeManager::GetElapsedTime() * 0.2f, 1.0f), 0.0f, 0.0f);
		noise.a.Scale(0.25f);
		noise.b.Scale(0.25f);
		noise.d.Scale(0.25f);
		gfxRenderState::SetTexTransform(0, 2, false, 0, 0);
		gfxRenderState::SetTexMatrix(0, noise);
		gfxRenderState::SetWorld(IconShadows[icon].Matrix);
		gfxRenderState::SetMaterial(&IconMaterials[LookIndex]);
		gfxRenderState::SetColor(PackColor(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z,
			alpha * look->m_iconColor.w));
		if (IconModels[icon])
			IconModels[icon]->Draw(IconModels[icon]->Shaders, 1);
		gfxRenderState::SetMaterial(&gfxMaterial::FlatWhite);
		vglColor3f(alpha * look->m_iconColor.x, alpha * look->m_iconColor.y, alpha * look->m_iconColor.z);
		IconShadows[icon].DrawOutline();
	}
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);

	// The disc on the street.
	gfxRenderState::Default();
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(0);
	gfxRenderState::SetWorld(Ground);
	gfxRenderState::SetTexture(0);
	vglBegin(gfxTriangleFan, NumDiscVertices + 1);
	vglColor(PackColor(look->m_innerDiscColor1));
	vgl_VERTEX_VCT1(0.0f, 0.1f, 0.0f);
	vglColor(PackColor(look->m_innerDiscColor2));
	for (int k = 0; k < NumDiscVertices; k++)
		vgl_VERTEX_VCT1(DiscVertices[k].x * LightRadius, DiscVertices[k].y + 0.1f, DiscVertices[k].z * LightRadius);
	vglEnd();

	float outerRadius = 10.0f;
	if (Checkpoint)
		outerRadius = Checkpoint->Radius;
	vglBegin(gfxTriangleStrip, NumDiscVertices * 2);
	vglColor(PackColor(look->m_outerDiscColor2));
	for (int l = 0; l < NumDiscVertices; l++) {
		vglColor(look->m_outerDiscColor1);
		vgl_VERTEX_VCT1(LightRadius * DiscVertices[l].x, DiscVertices[l].y + 0.1f, LightRadius * DiscVertices[l].z);
		vglColor(look->m_outerDiscColor2);
		vgl_VERTEX_VCT1(DiscVertices[l].x * outerRadius, DiscVertices[l].y + 0.1f, DiscVertices[l].z * outerRadius);
	}
	vglEnd();
}
