// 9 variants: only the order of a few fld/fadd and stores for the second and fourth corner
// 0x005220D0
void mcEnvMap::DrawLights()
{
	Matrix44 camera = gfxRenderState::GetCamera();
	camera.d.Set(Position->x, Position->y, Position->z, 1.0f);
	CubeMap->Begin();
	if (CurrentRace.NumViews == 1) {
		for (int side = gfxFrameCount % 2; side < gfxCubeMap::SideCount; side += 2) {
			CubeMap->BeginSide(camera, side);
			gfxRenderState::SetWorld(M34_IDENTITY);
			gfxRenderState::SetTexture(Glow);
			gfxRenderState::SetAlphaBlend(true);
			gfxRenderState::SetBlendSet((gfxBlendSet)7, 0x80);
			gfxRenderState::SetZCompare(gfxCompareAlways);
			gfxRenderState::SetZWriteEnable(false);
			const Matrix44 &view = gfxRenderState::GetCamera();
			Vector3 cameraRight(view.a.x, view.a.y, view.a.z);
			Vector3 cameraUp(view.b.x, view.b.y, view.b.z);
			for (int i = 0; i < GLOWS->NumDrawn; i++) {
				if ((GLOWS->Glows[i].Flags & glowInstance::STAR) && !(GLOWS->Glows[i].Flags & 0x20) && !(GLOWS->Glows[i].Distance > 50.0f)) {
					float size = GLOWS->Glows[i].SoftGlowSize * 2.0f;
					Vector3 position(GLOWS->Glows[i].Matrix.d.x, GLOWS->Glows[i].Matrix.d.y, GLOWS->Glows[i].Matrix.d.z);
					Vector3 right, up;
					right.Scale(cameraRight, size);
					up.Scale(cameraUp, size);
					Vector4 color;
					color.Scale(GLOWS->Glows[i].SoftGlowColor, GLOWS->Glows[i].Intensity);
					vglBegin(gfxTriangleFan, 4);
					vglCurrentColor = PackColor((const Vector3 &)color);
					vglTexCoord2f(1.0f, 1.0f);
					vgl_VERTEX_VCT1(position - right - up);
					vglTexCoord2f(0.0f, 1.0f);
					vgl_VERTEX_VCT1(position + right - up);
					vglTexCoord2f(0.0f, 0.0f);
					vgl_VERTEX_VCT1(position + right + up);
					vglTexCoord2f(1.0f, 0.0f);
					vgl_VERTEX_VCT1(position - right + up);
					vglEnd();
				}
			}
		}
	}
	CubeMap->End();
}

// 10 variants: only the place of one mov eax,[eax] (the x of the center)
// Round 11, 6 more (the sphere as a temporary, the result named, Objects[i]): the same 2 lines or more.
// Round 10: Set for the sphere: no change; single members: 71 lines.
// 0x005225F0
void mcEnvMap::DrawObjects()
{
	if (CurrentRace.NumViews == 1) {
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetAlphaBlend(true);
		Fog = gfxRenderState::GetFog();
		gfxRenderState::SetFog(false);
		Matrix44 camera;
		camera = gfxRenderState::GetCamera();
		CubeMap->Begin();
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxCullMode cull = gfxRenderState::GetCull();
		gfxRenderState::SetCull((gfxCullMode)3);
		gfxRenderState::SetBlendSet(gfxBlendNormal, 0x80);
		gfxRenderState::SetLighting(false);
		gfxRenderState::SetColor(0xffffffff);
		for (int side = gfxFrameCount % 2; side < gfxCubeMap::SideCount; side += 2) {
			CubeMap->BeginSide(camera, side);
			gfxViewport *viewport = gfxPipeline::m_Viewport;
			viewport->ComputeCullPlanes(0);
			for (int i = 0; i < NumObjects; i++) {
				Object &object = Objects[i];
				Vector4 sphere(object.Cullable->GetCenter().x, object.Cullable->GetCenter().y, object.Cullable->GetCenter().z, object.Model->Sphere.w);
				if (viewport->TestSphere(sphere)) {
					gfxRenderState::SetWorld(object.Matrix);
					if (object.Cpvs)
						object.Model->Draw(object.Cpvs, object.Model->Shaders, 0);
					else
						object.Model->Draw(object.Model->Shaders, 0);
				}
			}
		}
		CubeMap->End();
		gfxPipeline::m_Viewport->ComputeCullPlanes(0);
		gfxRenderState::SetFog(Fog);
		gfxRenderState::SetZWriteEnable(true);
		gfxRenderState::SetZCompare(gfxCompareLessEqual);
		gfxRenderState::SetAlphaBlend(true);
		gfxRenderState::SetAlphaCompare((gfxCompare)5);
		gfxRenderState::SetWorld(M34_IDENTITY);
		gfxRenderState::SetCull(cull);
	}
	NumObjects = 0;
}
