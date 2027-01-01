// Functions of src/mclevel/glows.cpp that are not exact yet, with the includes that they add to that file.
#include "gfx/sprites.h"

// 9 variants: the exe keeps InCity and Flags in bl and tests with dl = 1
// 0x0051B9D0
void mcGlow::Add(const glowInstance &glow)
{
	if (NumGlows > MaxNumGlows)
		MaxNumGlows = NumGlows;
	if (NumGlows >= 350)
		return;
	if (glow.Intensity <= 0.0f)
		return;
	Glows[NumGlows].Matrix = glow.Matrix;
	Glows[NumGlows].Directional = glow.Directional;
	Glows[NumGlows].GrowsWithDistance = glow.GrowsWithDistance;
	Glows[NumGlows].Flags = glow.Flags;
	Glows[NumGlows].StarColor = glow.StarColor;
	Glows[NumGlows].SoftGlowColor = glow.SoftGlowColor;
	Glows[NumGlows].ConeColor = glow.ConeColor;
	Glows[NumGlows].StripeColor.x = glow.StarColor.x * 0.125f;
	Glows[NumGlows].StripeColor.y = glow.StarColor.y * 0.15f;
	Glows[NumGlows].StripeColor.z = glow.StarColor.z * 0.5f;
	Glows[NumGlows].RoadColor = glow.RoadColor;
	Glows[NumGlows].StarSize = glow.StarSize;
	Glows[NumGlows].SoftGlowSize = glow.SoftGlowSize;
	Glows[NumGlows].ConeSize = glow.ConeSize;
	Glows[NumGlows].Unknown94 = glow.Unknown94;
	Glows[NumGlows].StripeWidth = glow.StripeWidth;
	Glows[NumGlows].StripeHeight = glow.StripeHeight;
	Glows[NumGlows].RoadWidth = glow.RoadWidth;
	Glows[NumGlows].RoadLength = glow.RoadLength;
	Glows[NumGlows].RoadOffset = glow.RoadOffset;
	Glows[NumGlows].StarOffset = glow.StarOffset;
	Glows[NumGlows].SoftGlowOffset = glow.SoftGlowOffset;
	Glows[NumGlows].ConeOffset = glow.ConeOffset;
	Glows[NumGlows].InCity = glow.InCity;
	Glows[NumGlows].Scale = glow.Scale;
	Glows[NumGlows].Intensity = glow.Intensity;
	Glows[NumGlows].Distance = glow.Distance;
	if (Glows[NumGlows].InCity) {
		if (Glows[NumGlows].Flags & glowInstance::STAR)
			NumCityStars++;
	} else {
		if (Glows[NumGlows].Flags & glowInstance::STAR)
			NumStars++;
	}
	if (Glows[NumGlows].Flags & glowInstance::SOFT_GLOW)
		NumSoftGlows++;
	if (Glows[NumGlows].Flags & glowInstance::CONE)
		NumCones++;
	if (Glows[NumGlows].Flags & glowInstance::STRIPE)
		NumStripes++;
	if (Glows[NumGlows].Flags & glowInstance::ROAD)
		NumRoadLights++;
	NumGlows++;
}

// 9 variants: the exe copies the three offsets with fld/fstp
// 0x0051E200
void mcGlow::AddCityLight(const Matrix34 &matrix, const mcLightType *type, bool on)
{
	glowInstance glow;
	Matrix34 offset;
	offset.Identity();
	glow.Matrix.Dot(matrix, offset);
	Vector3 target;
	target.Set(glow.Matrix.d.x + 0.001f, glow.Matrix.d.y - 1.0f, glow.Matrix.d.z);
	glow.Matrix.LookAt(target);
	if (on)
		glow.Distance = glow.Matrix.d.Dist(Camera.d);
	else
		glow.Distance = 0.0f;
	glow.SoftGlowColor = type->GlowColor;
	glow.StarColor = type->FlareColor;
	glow.ConeColor = type->ConeColor;
	glow.ConeOffset = type->ConeOffset;
	glow.SoftGlowOffset = type->GlowOffset;
	glow.StarOffset = type->FlareOffset;
	glow.ConeSize = type->ConeSize;
	glow.Unknown94 = type->ConeSize;
	glow.InCity = true;
	glow.Directional = false;
	glow.GrowsWithDistance = false;
	glow.SoftGlowSize = 1.0f;
	glow.StarSize = LEVEL->Conditions.FlareSize;
	glow.SoftGlowSize = LEVEL->Conditions.LightGlowSize;
	glow.Intensity = 1.0f;
	glow.Scale = 1.0f;
	glow.Flags = 0;
	if (type->DrawFlare)
		glow.Flags |= glowInstance::STAR;
	if (type->DrawGlow)
		glow.Flags |= glowInstance::SOFT_GLOW;
	if (type->DrawCone)
		glow.Flags |= glowInstance::CONE;
	float distMod = DistMod;
	if (!on)
		DistMod = 0.0f;
	float fov = Fov;
	Fov = 0.0f;
	ComputeIntensity(glow);
	Add(glow);
	Fov = fov;
	DistMod = distMod;
}

// 9 variants: only the place of one lea edx before the call of ComputeIntensity
// 0x0051F220
void mcGlow::AddTailLights(const Matrix34 &car, const Matrix34 *lights, int count, float brake, int)
{
	if (Unknown192) {
		glowInstance glow;
		float distance = car.d.Dist(Camera.d);
		for (int i = 0; i < count; i++) {
			glow.Distance = distance;
			glow.SoftGlowColor.Lerp(brake, TailLightColor, BrakeLightColor);
			glow.StarColor.Lerp(brake, TailLightColor, BrakeLightColor);
			glow.Directional = true;
			glow.GrowsWithDistance = false;
			glow.SoftGlowSize = Lerp(brake, TailLightGlowSize, BrakeLightGlowSize);
			glow.StarSize = Lerp(brake, TailLightStarSize, BrakeLightStarSize);
			glow.Intensity = 1.0f;
			glow.Matrix.Dot(lights[i], car);
			glow.Scale = 1.0f;
			glow.Flags = glowInstance::STAR | glowInstance::SOFT_GLOW | 0x20;
			float drawDistance = DrawDistance;
			DrawDistance = 300.0f;
			ComputeIntensity(glow);
			DrawDistance = drawDistance;
			Add(glow);
		}
	} else {
		float fov = Fov;
		Fov = 0.0f;
		Vector4 color(1.0f, 1.0f, 1.0f, 1.0f);
		AddLights(RearlightGlow2, car, count, lights, 0.5f, color, false, true, true);
		Fov = fov;
	}
}

// Which corners give the top and the bottom of the rectangle, for tests.
static int TopCorner;                                    // 0x006C2700
static int BottomCorner = 1;                             // 0x00662E6C

struct flareVertex {
	Vector3 Position;
	unsigned int Color;
	float s, t;
	float MaskS, MaskT;
};

// 10 variants: only the stack slots of the floats of the window, and the order of one addition in corners[0].z
// 0x0051AA80
void mcGlow::DrawMask(const Matrix34 &matrix, float width, float height, glowSample *sample, int count)
{
	for (int i = 0; i < 5; i++)
		DownSamples[i]->SetTexEnv(DownSamples[i]->TexEnv | gfxTexEnvAlpha | gfxTexEnvSmooth);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	if (!Unknown190)
		gfxRenderState::SetColorWrite(false, true);
	gfxRenderState::SetTexture(0);

	Vector3 right = (const Vector3 &)gfxRenderState::GetCamera().a;
	Vector3 up = (const Vector3 &)gfxRenderState::GetCamera().b;
	right.Scale(width);
	up.Scale(height);
	gfxRenderState::SetCull(gfxCullNone);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(false);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(0u);
	vgl_VERTEX_VCT1(matrix.d - right - up);
	vgl_VERTEX_VCT1(matrix.d - right + up);
	vgl_VERTEX_VCT1(matrix.d + right - up);
	vgl_VERTEX_VCT1(matrix.d + right + up);
	vglEnd();

	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	Vector3 lightRight, lightUp;
	lightRight = matrix.a;
	lightUp = matrix.b;
	lightRight.Scale(width);
	lightUp.Scale(height);
	vglBegin(gfxTriangleStrip, 4);
	vglColor(0xFFFFFFFF);
	vgl_VERTEX_VCT1(matrix.d - lightRight - lightUp);
	vgl_VERTEX_VCT1(matrix.d - lightRight + lightUp);
	vgl_VERTEX_VCT1(matrix.d + lightRight - lightUp);
	vgl_VERTEX_VCT1(matrix.d + lightRight + lightUp);
	vglEnd();
	gfxRenderState::SetCull(gfxCullNone);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetAlphaBlend(alphaBlend);

	Matrix44 composite = gfxRenderState::GetComposite();
	Vector4 corners[2];
	corners[1].Set(matrix.d.x - right.x - up.x, matrix.d.y - right.y - up.y, matrix.d.z - right.z - up.z, 1.0f);
	corners[0].Set(matrix.d.x + right.x + up.x, matrix.d.y + right.y + up.y, matrix.d.z + right.z + up.z, 1.0f);
	Vector4 projected[2];
	const gfxViewport::Window &window = gfxPipeline::m_Viewport->CurrentWindow;
	float windowWidth = window.Width;
	float left = window.X;
	float maxX = left + windowWidth - 1.0f;
	float minX = left + 1.0f;
	float windowHeight = window.Height;
	for (int j = 0; j < 2; j++) {
		composite.Transform(corners[j], projected[j]);
		float inverse = 1.0f / projected[j].w;
		projected[j].x = (projected[j].x * inverse + 1.0f) * windowWidth * 0.5f + left;
		projected[j].y = (1.0f - (projected[j].y * inverse + 1.0f) * 0.5f) * windowHeight + window.Y;
		projected[j].x = Clamp(projected[j].x, minX, maxX);
		float top = window.Y;
		projected[j].y = Clamp(projected[j].y, top + 1.0f, top + windowHeight - 1.0f);
	}
	DownSample((int)projected[0].x, (int)projected[TopCorner].y, (int)projected[1].x, (int)projected[BottomCorner].y, sample, count);
	gfxRenderState::SetColorWrite(true, true);
}

// 10 variants: the operand order when position is multiplied by distance, and the place of three instructions
// With three assignments in place of position.Set 11 lines differ (19 before). Another 4: no change.
// 0x0051DDD0
void mcGlow::DrawSun(float, float, float, float, float, float)
{
	if (!PCOptions.GetFullScreenEffects())
		return;
	if (((const Vector3 &)SunColor1).Mag() <= 0.05f || SunColor1.w <= 0.05f)
		return;
	gfxRenderState::SetFog(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	gfxRenderState::SetWorld(M34_IDENTITY);

	float size = SunSize1;
	Vector3 position(1.0f, 0.0f, 0.0f);
	position.RotateZ(SunElevation);
	position.RotateY(SunRot);
	float distance = gfxPipeline::m_Viewport->GetFarClip() - 20.0f;
	position.x *= distance;
	position.y *= distance;
	position.z *= distance;
	position += (const Vector3 &)gfxRenderState::GetCamera().d;
	Matrix34 matrix;
	matrix = Camera;
	matrix.d = position;
	DrawFlare(matrix, SunColor1, size, 5.0f, HeadlightGlow, NumDownSamples);

	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	Vector3 right = (const Vector3 &)gfxRenderState::GetCamera().a;
	Vector3 up = (const Vector3 &)gfxRenderState::GetCamera().b;
	right.Scale(SunSize2);
	up.Scale(SunSize2);
	gfxRenderState::SetTexture(HeadlightGlow);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	vglColor(SunColor2);
	vglBegin(gfxTriangleStrip, 4);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(position - right - up);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(position - right + up);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(position + right - up);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(position + right + up);
	vglEnd();
}

// 9 variants: three pairs of instructions in another order, the first where alphaBlend is stored
// 0x0051D660
void mcGlow::DrawFlare(const Matrix34 &matrix, const Vector4 &color, float size, float maskSize, gfxTexture *texture, int count)
{
	if (!UnknownFC)
		return;
	Vector4 position;
	position.Set(matrix.d.x, matrix.d.y, matrix.d.z, 1.0f);
	Matrix44 composite;
	composite = gfxRenderState::GetComposite();
	Vector4 projected;
	composite.Transform(position, projected);
	projected.x *= 1.0f / projected.w;
	projected.y *= 1.0f / projected.w;
	if (projected.x < -1.0f || projected.x > 1.0f || projected.y < -1.0f || projected.y > 1.0f)
		return;

	gfxRenderState::SetWorld(M34_IDENTITY);
	float scale = Clamp(matrix.d.Dist(Camera.d) * DistMod * 0.05f, 1.0f, 1000000.0f);
	float squareSize = scale * maskSize;
	glowSample sample;
	DrawMask(matrix, squareSize, squareSize, &sample, count);

	Vector3 right = (const Vector3 &)gfxRenderState::GetCamera().a;
	Vector3 up = (const Vector3 &)gfxRenderState::GetCamera().b;
	gfxRenderState::SetColorWrite(false, true);
	gfxTexture *mask = sample.Texture;
	gfxRenderState::SetTexture(mask);
	gfxRenderState::SetZCompare(gfxCompareAlways);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
	right.Scale(size * scale);
	up.Scale(size * scale);
	bool alphaBlend = gfxRenderState::GetAlphaBlend();
	gfxRenderState::SetAlphaBlend(false);
	gfxRenderState::SetBlendSet((gfxBlendSet)14, 0x80);
	gfxRenderState::SetAlphaBlend(alphaBlend);
	gfxRenderState::SetColorWrite(true, true);
	gfxRenderState::SetTexture(texture);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	gfxRenderState::SetTexture(0, texture);
	gfxRenderState::SetTexture(1, mask);
	gfxSetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
	gfxSetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
	gfxSetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_TEXTURE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
	gfxSetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
	gfxSetTextureStageState(1, D3DTSS_COLORARG1, D3DTA_CURRENT);
	gfxSetTextureStageState(1, D3DTSS_COLORARG2, D3DTA_TEXTURE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAARG1, D3DTA_CURRENT);
	gfxSetTextureStageState(1, D3DTSS_ALPHAARG2, D3DTA_TEXTURE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
	gfxSetTextureStageState(2, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(2, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

	flareVertex vertices[4];
	vertices[0].Position = matrix.d - right - up;
	vertices[0].Color = PackColor(color);
	vertices[0].s = 0.0f;
	vertices[0].t = 0.0f;
	vertices[0].MaskS = (float)(sample.Left + sample.Width) / mask->Width;
	vertices[0].MaskT = (float)(sample.Top + sample.Height) / mask->Height;
	vertices[1].Position = matrix.d - right + up;
	vertices[1].Color = PackColor(color);
	vertices[1].s = 0.0f;
	vertices[1].t = 1.0f;
	vertices[1].MaskS = (float)(sample.Left + sample.Width) / mask->Width;
	vertices[1].MaskT = (float)sample.Top / mask->Height;
	vertices[2].Position = matrix.d + right - up;
	vertices[2].Color = PackColor(color);
	vertices[2].s = 1.0f;
	vertices[2].t = 0.0f;
	vertices[2].MaskS = (float)sample.Left / mask->Width;
	vertices[2].MaskT = (float)(sample.Top + sample.Height) / mask->Height;
	vertices[3].Position = matrix.d + right + up;
	vertices[3].Color = PackColor(color);
	vertices[3].s = 1.0f;
	vertices[3].t = 1.0f;
	vertices[3].MaskS = (float)sample.Left / mask->Width;
	vertices[3].MaskT = (float)sample.Top / mask->Height;
	gfxSetVertexShader(0);
	lpD3DDevice->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2);
	DrawPrimitive(D3DPT_TRIANGLESTRIP, 4, vertices, sizeof(flareVertex));
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxRenderState::SetTexture(1, 0);

	if (Unknown190) {
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetTexture(DownSamples[0]);
		gfxDrawRect(40, 30, 240, 230, 0, 0, 128, 128, 0xFFFFFFFF, 0, 0, 0.0f);
		gfxRenderState::SetTexture(DownSamples[1]);
		gfxDrawRect(240, 30, 440, 230, 0, 0, 64, 64, 0xFFFFFFFF, 0, 0, 0.0f);
		gfxRenderState::SetTexture(DownSamples[2]);
		gfxDrawRect(440, 30, 640, 230, 0, 0, 32, 32, 0xFFFFFFFF, 0, 0, 0.0f);
		gfxRenderState::SetTexture(DownSamples[3]);
		gfxDrawRect(240, 230, 440, 430, 0, 0, 32, 32, 0xFFFFFFFF, 0, 0, 0.0f);
		gfxRenderState::SetTexture(DownSamples[4]);
		gfxDrawRect(440, 230, 640, 430, 0, 0, 32, 32, 0xFFFFFFFF, 0, 0, 0.0f);
	}
}

// 17 variants: the same code, but the pointer into Glows is kept at another member in the four sprite loops, and alpha * alpha * w is multiplied in another order. SOFT_GLOW reads InCity here without using it.
// 0x0051E4C0
void mcGlow::DrawGlows()
{
	gfxRenderState::Default();
	gfxRenderState::SetCull(gfxCullClockwise);
	gfxRenderState::SetBlendSet(gfxBlendAdd, 0x80);
	gfxRenderState::SetFog(false);
	gfxRenderState::SetZCompare(gfxCompareLessEqual);
	gfxRenderState::SetZWriteEnable(false);
	gfxRenderState::SetWorld(M34_IDENTITY);
	glowCondition condition;
	condition.Blend(CurrentFoggyVal, CurrentBrightVal, *Clear, *Foggy, *Bright);

	Vector3 position;
	Vector4 color;
	gfxSprite sprites[300];
	gfxSpriteFrame frames[300];
	int count = 0;
	if (NumStars) {
		gfxRenderState::SetTexture(HeadlightStar);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if ((glow.Flags & glowInstance::STAR) && !glow.InCity) {
				color.Set(condition.StarMultiply.x * glow.StarColor.x, condition.StarMultiply.y * glow.StarColor.y, condition.StarMultiply.z * glow.StarColor.z, condition.StarMultiply.w * glow.StarColor.w);
				color.Scale(glow.Intensity);
				position = glow.Matrix.d;
				position.y += glow.StarOffset;
				float size = glow.Scale * glow.StarSize * condition.StarScale;
				sprites[count].Position = position;
				sprites[count].Size = size;
				sprites[count].Color = PackColor(color.x, color.y, color.z, color.w);
				frames[count].Angle = 0;
				frames[count].Frame = 0;
				count++;
			}
		}
		gfxDrawSprites(1, sprites, frames, count);
	}

	count = 0;
	if (NumCityStars) {
		gfxRenderState::SetTexture(GlowStar);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if ((glow.Flags & glowInstance::STAR) && glow.InCity) {
				color.Set(condition.StarMultiply.x * glow.StarColor.x, condition.StarMultiply.y * glow.StarColor.y, condition.StarMultiply.z * glow.StarColor.z, condition.StarMultiply.w * glow.StarColor.w);
				color.Scale(glow.Intensity);
				position = glow.Matrix.d;
				position.y += glow.StarOffset;
				float size = condition.StarScale * glow.StarSize;
				sprites[count].Position = position;
				sprites[count].Size = size;
				sprites[count].Color = PackColor(color.x, color.y, color.z, color.w);
				frames[count].Angle = 0;
				frames[count].Frame = 0;
				count++;
			}
		}
		gfxDrawSprites(1, sprites, frames, count);
	}

	count = 0;
	if (NumSoftGlows) {
		gfxRenderState::SetTexture(HeadlightGlow);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if (glow.Flags & glowInstance::SOFT_GLOW) {
				color.Set(condition.SoftGlowMultiply.x * glow.SoftGlowColor.x, condition.SoftGlowMultiply.y * glow.SoftGlowColor.y, condition.SoftGlowMultiply.z * glow.SoftGlowColor.z, condition.SoftGlowMultiply.w * glow.SoftGlowColor.w);
				color.Scale(glow.Intensity);
				position = glow.Matrix.d;
				position.y += glow.SoftGlowOffset;
				float size = condition.SoftGlowScale * glow.SoftGlowSize;
				sprites[count].Position = position;
				sprites[count].Size = size;
				sprites[count].Color = PackColor(color.x, color.y, color.z, color.w);
				frames[count].Angle = 0;
				frames[count].Frame = 0;
				count++;
			}
		}
		gfxDrawSprites(1, sprites, frames, count);
	}

	count = 0;
	if (NumCones) {
		gfxRenderState::SetTexture(GlowCone);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if (glow.Flags & glowInstance::CONE) {
				color.Set(condition.ConeMultiply.x * glow.ConeColor.x, condition.ConeMultiply.y * glow.ConeColor.y, condition.ConeMultiply.z * glow.ConeColor.z, condition.ConeMultiply.w * glow.ConeColor.w);
				color.Scale(glow.Intensity);
				position = glow.Matrix.d;
				position.y += glow.ConeOffset;
				float size = condition.ConeScale * glow.Unknown94;
				position.y -= size * 0.5f;
				sprites[count].Position = position;
				sprites[count].Size = size;
				sprites[count].Color = PackColor(color.x, color.y, color.z, color.w);
				frames[count].Angle = 0;
				frames[count].Frame = 0;
				count++;
			}
		}
		gfxDrawSprites(1, sprites, frames, count);
	}

	Vector3 cameraRight = (const Vector3 &)gfxRenderState::GetCamera().a;
	Vector3 cameraUp = (const Vector3 &)gfxRenderState::GetCamera().b;
	gfxCullMode cull = gfxRenderState::GetCull();
	gfxRenderState::SetCull(gfxCullNone);
	if (NumStripes) {
		gfxRenderState::SetTexture(0);
		for (int i = 0; i < NumGlows; i++) {
			const glowInstance &glow = Glows[i];
			if (glow.Flags & glowInstance::STRIPE) {
				Vector3 position = glow.Matrix.d;
				float alpha = glow.Intensity * glow.Intensity * glow.Intensity * glow.Intensity;
				Vector3 right, up;
				right.Scale(cameraRight, glow.StripeWidth);
				up.Scale(cameraUp, glow.StripeHeight * 2.0f);
				vglBegin(gfxTriangleFan, 6);
				vglColor(PackColor(glow.StripeColor.x, glow.StripeColor.y, glow.StripeColor.z, alpha * alpha * glow.StripeColor.w));
				vgl_VERTEX_VCT1(position);
				vglColor(PackColor(glow.StripeColor.x, glow.StripeColor.y, glow.StripeColor.z, 0.0f));
				vgl_VERTEX_VCT1(position - right);
				vgl_VERTEX_VCT1(position + up);
				vgl_VERTEX_VCT1(position + right);
				vgl_VERTEX_VCT1(position - up);
				vgl_VERTEX_VCT1(position - right);
				vglEnd();
			}
		}
	}
	gfxRenderState::SetCull(cull);
	gfxRenderState::SetZWriteEnable(true);
	NumDrawn = NumGlows;
	NumGlows = 0;
	NumStars = 0;
	NumSoftGlows = 0;
	NumCones = 0;
	NumCityStars = 0;
	NumStripes = 0;
}
