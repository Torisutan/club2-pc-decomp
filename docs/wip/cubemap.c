// Functions of src/age/gfx/cubemap.c that are not exact yet.

// 40 lines, size and frame right. The last column is -x.Dot(position) with a position of 0: that gives the signs. Left: the order of the
// factors in the cross products and of the terms in the first two sums (retail z, y, x). About 30 forms: Cross with two arguments, with one,
// operator %, written out both ways, turned round and negated; the sum with Dot, DotProduct and written out.
// Without any effect: the order and place of the declarations, each vector declared where it is set, position.Dot(x), 1 to 100 more declarations before it.
// A helper for the part after the switch is called, not expanded.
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
	m.a.Set(x.x, x.y, x.z, -x.Dot(position));
	m.b.Set(y.x, y.y, y.z, -y.Dot(position));
	m.c.Set(z.x, z.y, z.z, -z.Dot(position));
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

