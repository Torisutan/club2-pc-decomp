// Belongs in src/mcgame/checkpoint.c, DrawGoal before FUN_00493290 and Draw after it. Lines that differ do not count stack offsets.
//
// DrawGoal (0x004922F0): 9 lines of 890 differ. The retail code adds halfHeight to matrix.d.y after the copy, ours to position.y.
// "matrix.d.y += halfHeight; matrix.d.y -= halfHeight;" is the likely source, but there the compiler stores halfHeight and loads it
// again (13 lines). The rest is the order of two stores and padding. 19 variants tried.
//
// mcCheckpointMarker::Draw (0x004932F0): 82 lines of 1,407 differ, not counting esi against edi either.
// - The LookAt and Rotate calls for the arrow are right, but the retail code has the blocks for !Next and for !unordered moved behind
//   the others. With "if (!unordered) ... else" 44 lines differ, but then the jump is the wrong way round. With both Rotate branches
//   written out twice it is worse.
// - In the strip the retail code loads LightRadius before the vertex, whatever the order in the source.
// 9 variants tried.
// NumDiscVertices has to be global here and not static: with static the compiler unrolls both loops over the disc, the retail code does not.
//
// Both need these, which are not in the headers because nothing exact uses them. Names are ours.
//
// gfx/vgl.h:
// // The exe has a copy that is not inlined at 0x0045CAE0.
// inline void vgl_VERTEX_VCT1(const Vector3 &position)
// {
//     vglBufferVertex *vertex = vglCurrentVertex;
//     vertex->x = position.x;
//     vertex->y = position.y;
//     vertex->z = position.z;
//     vertex->Color = vglCurrentColor;
//     vertex->s = vglCurrentS;
//     vertex->t = vglCurrentT;
//     vglCurrentVertex++;
// }
//
// gfx/color.h:
// // Our overload, for the same with three parts.
// inline unsigned int PackColor(float red, float green, float blue)
// {
//     return ((0xffffff00 | (unsigned char)(red * 255.0f)) << 8 | (unsigned char)(green * 255.0f)) << 8 | (unsigned char)(blue * 255.0f);
// }
//
// gfx/viewport.h, in gfxViewport:
//     // True if both spheres are outside of the same side, and so everything between them. The exe has a copy that is not inlined at
//     // 0x00491EB0. Our name.
//     bool IsCapsuleCulled(const Vector4 &start, const Vector4 &end)
//     {
//         Vector4 startCenter(start.x, start.y, start.z, 1.0f);
//         Vector4 endCenter(end.x, end.y, end.z, 1.0f);
//         float startRadius = start.w;
//         float endRadius = end.w;
//         Vector4 startNear, endNear;
//         startNear.Dot(startCenter, CullNear);
//         endNear.Dot(endCenter, CullNear);
//         if (startNear.x > startRadius && endNear.x > endRadius)
//             return true;
//         if (startNear.y > startRadius && endNear.y > endRadius)
//             return true;
//         if (startNear.z > startRadius && endNear.z > endRadius)
//             return true;
//         Vector4 startFar, endFar;
//         startFar.Dot(startCenter, CullFar);
//         endFar.Dot(endCenter, CullFar);
//         if (startFar.x > startRadius && endFar.x > endRadius)
//             return true;
//         if (startFar.y > startRadius && endFar.y > endRadius)
//             return true;
//         if (startFar.z > startRadius && endFar.z > endRadius)
//             return true;
//         return false;
//     }
//
// mcgame/checkpoint.h, in mcCheckpointMarker:
//     void SetLightRadius(float radius) { LightRadius = radius; }
//     void SetLightHeight(float height) { LightHeight = height; }
//
#include "gfx/color.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "data/random.h"
#include "gfx/viewport.h"
#include "vector/mathutil.h"

static float GoalSmoke;                                  // where the smoke of all goals is, goes up and down between 0 and 2
static float MarkerSmoke;                                // the same for the checkpoints

static bool ShowCheckpoints = true;
static bool GoalSmokeRises = true;
static bool MarkerSmokeRises = true;

// 0x004922F0
void DrawGoal(const Vector3 &position, float height, float radius, bool flag, bool ctf)
{
	if (!ShowCheckpoints)
		return;
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)2, 128);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetLighting(false);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetTexture(NoiseTexture);
	Matrix34 world;
	world.Identity3x3();
	world.d = position;
	gfxRenderState::SetWorld(world);
	mcCP *look = Looks[mcCP::CTF_PICKUP];
	if (!flag)
		look = Looks[mcCP::CTF_DROPOFF];

	if (GoalSmokeRises)
		GoalSmoke += datTimeManager::GetSeconds() * look->m_smokeRate;
	else
		GoalSmoke -= datTimeManager::GetSeconds() * look->m_smokeRate;
	if (GoalSmoke > 2.0f)
		GoalSmokeRises = !GoalSmokeRises;
	else if (GoalSmoke <= 0.0f)
		GoalSmokeRises = !GoalSmokeRises;

	gfxRenderState::SetCull(gfxCullNone);
	if (LightModel) {
		gfxRenderState::SetColor(PackColor(look->m_lightColor));
		gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
		Matrix34 matrix;
		Vector3 camera((const Vector3 &)gfxRenderState::GetCamera().d);
		matrix.d = world.d;
		matrix.c = camera - matrix.d;
		matrix.c.y = 0.0f;
		matrix.c.Normalize();
		matrix.b.Set(0.0f, 1.0f, 0.0f);
		matrix.a.Cross(matrix.c, matrix.b);
		matrix.Scale(radius, height * 0.5f, radius);
		gfxRenderState::SetWorld(matrix);
		LightModel->Draw(LightModel->Shaders, 1);
	}

	gfxRenderState::SetTexture(NoiseTexture);
	gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	Matrix34 matrix;
	matrix.Identity3x3();
	matrix.d = position;
	float halfHeight = height * 0.5f;
	matrix.d.y = halfHeight + position.y - halfHeight;
	matrix.c = (const Vector3 &)gfxRenderState::GetCamera().d - world.d;
	matrix.c.y = 0.0f;
	matrix.c.Normalize();
	matrix.b.Set(0.0f, 1.0f, 0.0f);
	matrix.a.Cross(matrix.c, matrix.b);
	matrix.Scale(radius, halfHeight, radius);
	gfxRenderState::SetWorld(matrix);
	float smokeScale = height * 0.05f;
	gfxRenderState::SetTexTransform(0, 2, false, 0, 0);
	gfxRenderState::SetColor(PackColor(look->m_smoke1Color));
	Matrix44 smoke;
	smoke.Identity();
	smoke.b.Scale(smokeScale);
	smoke.c.x = GoalSmoke;
	gfxRenderState::SetTexMatrix(0, smoke);
	SmokeModel->Draw(SmokeModel->Shaders, 1);
	smoke.Identity();
	smoke.c.x = -GoalSmoke;
	smoke.b.Scale(smokeScale);
	gfxRenderState::SetTexMatrix(0, smoke);
	gfxRenderState::SetColor(PackColor(look->m_smoke2Color));
	SmokeModel->Draw(SmokeModel->Shaders, 1);
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);

	int icon;
	if (flag)
		icon = ctf ? ICON_FLAG : ICON_BOMB;
	else
		icon = ICON_CHECKER;
	Matrix34 iconMatrix;
	iconMatrix.Identity3x3();
	iconMatrix.d.Set(position);
	if (flag)
		iconMatrix.Rotate(iconMatrix.b, datTimeManager::GetElapsedTime() * -2.0f);
	else {
		iconMatrix.a.Set((const Vector3 &)gfxRenderState::GetCamera().a);
		iconMatrix.b.Set((const Vector3 &)gfxRenderState::GetCamera().b);
		iconMatrix.c.Set((const Vector3 &)gfxRenderState::GetCamera().c);
	}
	iconMatrix.Scale(look->m_iconScale);
	iconMatrix.d.y += look->m_iconHeight;
	IconShadows[icon].SetMatrix(iconMatrix);
	gfxRenderState::SetBlendSet((gfxBlendSet)11, 128);
	gfxRenderState::SetWorld(M34_IDENTITY);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	gfxRenderState::SetColor(0xffffffff);
	IconShadows[icon].FindOutline((const Vector3 &)gfxRenderState::GetCamera().d);
	if (IconShadows[icon].NumOutlineEdges) {
		for (int i = 0; i < IconShadows[icon].NumEdges; i++) {
			if (IconShadows[icon].Edges[i].IsOutline) {
				vglBegin(gfxLines, 2);
				float t = (float)i / IconShadows[icon].NumEdges;
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[i].Vertices[1]];
				start.Dot(IconShadows[icon].Matrix);
				end.Dot(IconShadows[icon].Matrix);
				Vector3 point;
				point.Lerp(LocalRandom.frand(), start, end);
				vglColor(look->m_lineStartColor);
				vglTexCoord2f(0.0f, t);
				vgl_VERTEX_VCT1(world.d);
				vglColor(look->m_lineEndColor);
				vglTexCoord2f(1.0f, t);
				vgl_VERTEX_VCT1(point);
				vglEnd();
			}
		}
		for (int j = 0; j < IconShadows[icon].NumEdges; j++) {
			if (IconShadows[icon].Edges[j].IsOutline) {
				vglBegin(gfxTriangles, 3);
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[j].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[j].Vertices[1]];
				float light = LocalRandom.frand() * 0.25f + 0.25f;
				start.Dot(IconShadows[icon].Matrix);
				end.Dot(IconShadows[icon].Matrix);
				vglTexCoord2f(GoalSmoke, 0.0f);
				vglColor3f(light * look->m_lineStartColor.x, light * look->m_lineStartColor.y, light * look->m_lineStartColor.z);
				vgl_VERTEX_VCT1(world.d);
				vglTexCoord2f(GoalSmoke, 1.0f);
				vglColor3f(light * look->m_lineEndColor.x, light * look->m_lineEndColor.y, light * look->m_lineEndColor.z);
				vgl_VERTEX_VCT1(start);
				vglTexCoord2f(GoalSmoke + 1.0f, 1.0f);
				vgl_VERTEX_VCT1(end);
				vglEnd();
			}
		}
	}

	float light = LocalRandom.frand() * (look->m_iconColor.w * 0.2f) + 0.8f;
	Matrix44 noise;
	noise.Identity();
	noise.c.Set(0.0f, fmodf(datTimeManager::GetElapsedTime() * 0.2f, 1.0f), 0.0f, 0.0f);
	noise.a.Scale(0.25f);
	noise.b.Scale(0.25f);
	noise.d.Scale(0.25f);
	gfxRenderState::SetTexTransform(0, 2, false, 0, 0);
	gfxRenderState::SetTexMatrix(0, noise);
	gfxRenderState::SetWorld(IconShadows[icon].Matrix);
	gfxRenderState::SetColor(PackColor(light * look->m_iconColor.x, light * look->m_iconColor.y, light * look->m_iconColor.z));
	gfxRenderState::SetAlphaBlend(true);
	gfxRenderState::SetBlendSet((gfxBlendSet)7, 128);
	if (IconModels[icon])
		IconModels[icon]->Draw(IconModels[icon]->Shaders, 1);
	vglColor3f(light * look->m_iconColor.x, light * look->m_iconColor.y, light * look->m_iconColor.z);
	IconShadows[icon].DrawOutline();
	gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
	gfxRenderState::SetCull(gfxCullClockwise);
}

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
		for (int j = 0; j < IconShadows[icon].NumEdges; j++) {
			if (IconShadows[icon].Edges[j].IsOutline) {
				Vector3 start, end;
				start = IconShadows[icon].Vertices[IconShadows[icon].Edges[j].Vertices[0]];
				end = IconShadows[icon].Vertices[IconShadows[icon].Edges[j].Vertices[1]];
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
