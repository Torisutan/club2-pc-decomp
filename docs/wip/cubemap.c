// Functions of src/age/gfx/cubemap.c that are not exact yet.

// tried in 10 forms (Cross and Dot, written out, operators, signs). Differs: the order of the factors in the cross products, and the
// last column is (x + y + z) * 0 without a change of sign, that of the third row z.x * 0 - z.y * 0 - z.z * 0.
// Looks from the origin to the middle of a side.
// 0x005E9730
static void MakeSideMatrix(int side, Matrix44 &m)
{
	Vector3 direction(1.0f, 0.0f, 0.0f);
	Vector3 up(0.0f, 1.0f, 0.0f);
	switch (side) {
	case D3DCUBEMAP_FACE_POSITIVE_X:
		direction.Set(1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_X:
		direction.Set(-1.0f, 0.0f, 0.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_POSITIVE_Y:
		direction.Set(0.0f, 1.0f, 0.0f);
		up.Set(0.0f, 0.0f, -1.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_Y:
		direction.Set(0.0f, -1.0f, 0.0f);
		up.Set(0.0f, 0.0f, 1.0f);
		break;
	case D3DCUBEMAP_FACE_POSITIVE_Z:
		direction.Set(0.0f, 0.0f, 1.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	case D3DCUBEMAP_FACE_NEGATIVE_Z:
		direction.Set(0.0f, 0.0f, -1.0f);
		up.Set(0.0f, 1.0f, 0.0f);
		break;
	}
	Vector3 position(0.0f, 0.0f, 0.0f);
	Vector3 z, x, y;
	z.Negate(direction);
	x.Cross(z, up);
	x.Normalize();
	y.Cross(x, z);
	y.Normalize();
	m.a.Set(x.x, x.y, x.z, x.Dot(position));
	m.b.Set(y.x, y.y, y.z, y.Dot(position));
	m.c.Set(z.x, z.y, z.z, z.Dot(position));
	m.d.Set(0.0f, 0.0f, 0.0f, 1.0f);
}

// exact, but it needs MakeSideMatrix, a static function, in the same file.
// 0x005E9990
void gfxCubeMap::BeginSide(Matrix44 camera, int side)
{
	lpD3DDevice->SetRenderTarget(0, Sides[side]);
	lpD3DDevice->SetDepthStencilSurface(DepthSurfaces[side]);
	gfxPipeline::SetViewport(Viewport);
	Matrix44 sideMatrix;
	MakeSideMatrix(side, sideMatrix);
	Matrix44 view;
	view.Dot(camera, sideMatrix);
	gfxRenderState::SetCamera(view);
}

// differs in 2 lines: retail clears Reflecting before the two function pointers, whatever the order here (9 variants).
// 0x005E9AD0
void gfxCubeMap::EndReflection()
{
	gfxModelBindHook = 0;
	gfxBeginShader = 0;
	Reflecting = false;
	lpD3DDevice->SetFVF(D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_TEX1);
	gfxSetPixelShader(0);
	gfxSetRenderState(D3DRS_SPECULARENABLE, FALSE);
	gfxSetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
	gfxSetTextureStageState(1, D3DTSS_TEXCOORDINDEX, 1);
	gfxSetTextureStageState(1, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
	lpD3DDevice->SetTexture(1, 0);
	gfxDisableNextStage = true;
}

// differs only in the release of WhiteTexture: retail takes the address of RefCount and tests a copy of the new value (8 variants).
// 0x005E9DB0
gfxCubeMap::~gfxCubeMap()
{
	if (SavedTarget)
		SavedTarget->Release();
	if (SavedDepth)
		SavedDepth->Release();
	if (Viewport)
		Viewport->Release();
	if (SavedViewport)
		SavedViewport->Release();
	if (WhiteTexture) {
		int count = --WhiteTexture->RefCount;
		if (count == 0) {
			delete WhiteTexture;
			WhiteTexture = 0;
		}
	}
	for (int i = 0; i < SideCount; i++) {
		if (Sides[i])
			Sides[i]->Release();
		gfxReleaseResource(DepthSurfaces[i]);
	}
	gfxReleaseResource(Texture);
	Texture = 0;
}
