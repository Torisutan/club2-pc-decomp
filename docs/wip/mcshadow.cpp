// Functions of src/mceffects/mcshadow.cpp that are not exact yet. The variables are in that file.
#include "../../src/mceffects/mcshadow.cpp"

// 18 instructions differ, 10 variants: the order of the products where position is transformed (exe: y * b, z * c, x * a).
// Round 9 (13 more): Dot, Set, TransformPoint, products through DotProduct with six floats: no change or worse.
// 0x0050BB30
void mcShadowModel::FindOutline(const Vector3 &position)
{
	NumOutlineEdges = 0;
	NumFrontTriangles = 0;
	Matrix34 inverse;
	inverse.Inverse(Matrix);
	Vector3 eye = position;
	inverse.Transform(eye);
	for (int i = 0; i < NumEdges; i++) {
		Vector3 a, b;
		a = Vertices[Triangles[Edges[i].Triangles[0]].Vertices[0]];
		b = Vertices[Triangles[Edges[i].Triangles[1]].Vertices[0]];
		Vector3 toA, toB;
		toA.Subtract(a, eye);
		toB.Subtract(b, eye);
		float dotA = toA.Dot(Triangles[Edges[i].Triangles[0]].Normal);
		float dotB = toB.Dot(Triangles[Edges[i].Triangles[1]].Normal);
		if (dotA >= 0.0f) {
			Triangles[Edges[i].Triangles[0]].FacesCamera = 1;
			NumFrontTriangles++;
		} else
			Triangles[Edges[i].Triangles[0]].FacesCamera = 0;
		if (dotB >= 0.0f) {
			Triangles[Edges[i].Triangles[1]].FacesCamera = 1;
			NumFrontTriangles++;
		} else
			Triangles[Edges[i].Triangles[1]].FacesCamera = 0;
		if ((dotA < 0.0f && dotB > 0.0f) || (dotA > 0.0f && dotB < 0.0f)) {
			Edges[i].IsOutline = true;
			NumOutlineEdges++;
		} else
			Edges[i].IsOutline = false;
	}
}

// Only the frame differs, 12 variants: ours is 12 bytes larger, because the position of the camera gets a place of its own.
// In the exe its z is where the parameter light was.
// Now 6 lines: shadowLight.Position is set last. Left: the exe keeps the x of camera - matrix.d where the parameter matrix was, ours where
// alpha was. About 30 variants.
// 0x0050C0D0
void mcCarShadow::DrawVolume(const Matrix34 &matrix, Vector3 light, float, float length, float alpha, bool stencil)
{
	gfxRenderState::SetWorld(matrix);
	Vector3 direction;
	direction.Subtract(matrix.d, light);
	float distance = direction.Mag();
	direction.Scale(1.0f / distance);
	float t = distance > 15.0f ? (distance - 15.0f) * (1.0f / 15.0f) : 0.0f;
	if (t > 1.0f)
		t = 1.0f;
	alpha *= 1.0f - t;
	Vector3 camera = (const Vector3 &)gfxRenderState::GetCamera().d;
	float fade = 1.0f - camera.Dist2(matrix.d) * (1.0f / (75.0f * 75.0f));
	alpha *= fade < 0.0f ? 0.0f : fade > 1.0f ? 1.0f : fade;
	bool useStencil = Kind && stencil;
	float shade = alpha * 0.05f * 255.0f;
	unsigned int color = ((0xffffff00 | (unsigned char)shade) << 8 | (unsigned char)shade) << 8 | (unsigned char)shade;
	gfxShadowLight shadowLight;
	shadowLight.Unknown0c.Zero();
	shadowLight.Unknown18 = -1.0f;
	shadowLight.Position.Set(direction);
	shadowLight.Directional = 1;
	gfxRenderState::SetTexture(0, 0);
	gfxRenderState::SetColorWrite(true, false);
	if (alpha >= 0.003f) {
		if (useStencil)
			Models[Kind]->ClearShadows();
		Models[Kind]->DrawVolume(&shadowLight, length, 1, &matrix, color, color, color, color, true, useStencil);
		if (Kind && Rider && RiderModel && stencil) {
			Matrix34 *bones = (Matrix34 *)_alloca(Rider->Data->BoneCount * sizeof(Matrix34));
			gfxRenderState::SetWorld(gfxIdentity);
			Rider->Attach(bones);
			RiderModel->DrawVolume(&shadowLight, length, Rider->Data->BoneCount, bones, color, color, color, color, true, useStencil);
		}
		if (useStencil)
			Models[Kind]->DrawShadows(color, false);
	}
	gfxRenderState::SetColorWrite(true, false);
}
