// Functions of src/age/gfx/edgemodel.c that are not exact yet.

// differs in 4 lines: the order of two factors in the second line of Cross (9 variants: Set, %, written out, a local normal, a reference).
// 0x005EA2E0
void gfxEdgePacket::GetNormals(const Vector3 *vertices, Vector3 *normals) const
{
	for (int i = 0; i < TriangleCount; i++) {
		const Triangle &triangle = Triangles[i];
		const Vector3 &vertex0 = vertices[triangle.Vertex0];
		const Vector3 &vertex1 = vertices[triangle.Vertex1];
		const Vector3 &vertex2 = vertices[triangle.Vertex2];
		Vector3 side1, side2;
		side1.Subtract(vertex1, vertex0);
		side2.Subtract(vertex2, vertex0);
		normals[i].Cross(side1, side2);
	}
}

// differs in 2 lines: the order of the factors of side1.z * side2.y (9 variants).
// 0x005EA3A0
bool IsFrontFace(const Vector3 &vertex0, const Vector3 &vertex1, const Vector3 &vertex2)
{
	Vector3 side1, side2, normal, direction;
	side1.Subtract(vertex1, vertex0);
	side2.Subtract(vertex2, vertex0);
	normal.Cross(side1, side2);
	const Vector4 &camera = gfxRenderState::GetCamera().d;
	direction.Set(camera.x, camera.y, camera.z);
	direction.Subtract(vertex0);
	if (direction.Dot(normal) < 0.0f)
		return true;
	return false;
}

// the calls, branches and stack use agree; the vector sums use their temporaries in another order, and so other registers (9 variants).
static Vector4 NearPlane;								// 0x00858318, only written

// 0x005EC140
void gfxEdgePacket::DrawVolume(const gfxShadowLight *light, float distance, const Matrix34 *bones, unsigned int frontColor, unsigned int backColor,
	unsigned int frontCapColor, unsigned int backCapColor, bool drawNearCap, const Vector3 *vertices, const Vector3 *normals,
	bool drawCaps, bool drawFront, bool drawBack)
{
	gfxRenderState::SetWorld(gfxIdentity);
	const Matrix44 &camera = gfxRenderState::GetCamera();
	NearPlane.Set(camera.c.x, camera.c.y, camera.c.z,
		camera.d.x * camera.c.x + camera.d.y * camera.c.y + camera.d.z * camera.c.z - gfxPipeline::m_Viewport->GetNearClip() * 1.01f);

	Vector3 direction = light->Position;
	Vector3 *offsets = 0;
	Vector3 offset(0.0f, 0.0f, 0.0f);
	int i;
	if (!light->Directional) {
		direction.Subtract(bones->d, light->Position);
		direction.Normalize();
		offsets = (Vector3 *)alloca(VertexCount * sizeof(Vector3));
		for (i = 0; i < VertexCount; i++) {
			offsets[i].Subtract(vertices[i], light->Position);
			offsets[i].Normalize();
			offsets[i].Scale(distance);
		}
	}
	else
		offset = direction * distance;

	for (i = 0; i < EdgeCount; i++) {
		const Edge &edge = Edges[i];
		const Vector3 *normal0 = &normals[edge.Triangle0];
		const Vector3 *normal1 = edge.Triangle1 >= 0 ? &normals[edge.Triangle1] : 0;
		const Vector3 *offset0, *offset1;
		if (!light->Directional) {
			offset0 = &offsets[edge.Vertex0];
			offset1 = &offsets[edge.Vertex1];
		}
		else {
			offset0 = &offset;
			offset1 = &offset;
		}
		float side = direction.Dot(*normal0);
		if (side > 0.0f && (!normal1 || direction.Dot(*normal1) <= 0.0f)) {
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0 = vertices[edge.Vertex0] + *offset0;
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1 = vertices[edge.Vertex1] + *offset1;
			if (IsFrontFace(near0, far0, near1)) {
				if (drawFront) {
					AddSide(near0, far0, near1, frontColor);
					AddSide(near1, far0, far1, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near0, far0, near1, backColor);
				AddSide(near1, far0, far1, backColor);
			}
		}
		else if ((!normal1 || direction.Dot(*normal1) > 0.0f) && side <= 0.0f) {
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1 = vertices[edge.Vertex1] + *offset1;
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0 = vertices[edge.Vertex0] + *offset0;
			if (IsFrontFace(near1, far1, near0)) {
				if (drawFront) {
					AddSide(near1, far1, near0, frontColor);
					AddSide(near0, far1, far0, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near1, far1, near0, backColor);
				AddSide(near0, far1, far0, backColor);
			}
		}
	}

	if (drawCaps) {
		for (i = 0; i < TriangleCount; i++) {
			const Triangle &triangle = Triangles[i];
			if (triangle.Unique && direction.Dot(normals[i]) > 0.0f) {
				Vector3 far0, far1, far2;
				if (!light->Directional) {
					far0 = vertices[triangle.Vertex0] + offsets[triangle.Vertex0];
					far1 = vertices[triangle.Vertex1] + offsets[triangle.Vertex1];
					far2 = vertices[triangle.Vertex2] + offsets[triangle.Vertex2];
				}
				else {
					far0 = vertices[triangle.Vertex0] + offset;
					far1 = vertices[triangle.Vertex1] + offset;
					far2 = vertices[triangle.Vertex2] + offset;
				}
				if (IsFrontFace(far2, far1, far0)) {
					if (drawFront)
						AddSide(far2, far1, far0, frontCapColor);
				}
				else if (drawBack)
					AddSide(far2, far1, far0, backCapColor);
				if (drawNearCap) {
					const Vector3 &near0 = vertices[triangle.Vertex0];
					const Vector3 &near1 = vertices[triangle.Vertex1];
					const Vector3 &near2 = vertices[triangle.Vertex2];
					if (IsFrontFace(near0, near1, near2)) {
						if (drawFront)
							AddSide(near0, near1, near2, frontCapColor);
					}
					else if (drawBack)
						AddSide(near0, near1, near2, backCapColor);
				}
			}
		}
	}
	Flush();
	gfxRenderState::SetClipping(true);
}
