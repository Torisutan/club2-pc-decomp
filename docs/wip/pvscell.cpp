// 9 variants: the exe keeps the count in another register than the constant 0, which moves much of the rest
// 0x0051FCC0
void mcOccluderSystem::Update(const Vector3 &position, const Vector3 &direction, int view, const Matrix34 &camera)
{
	if (!Polys) {
		NumVolumes[view] = 0;
		return;
	}
	Vector3 from;
	if (!Frozen) {
		Views[view].Set(position, direction);
		Views[view].Camera.Set(camera);
		from = position;
	} else {
		from = Views[view].Position;
	}
	if (!Enabled) {
		NumVolumes[view] = 0;
		return;
	}
	int count = 0;
	for (int i = 0; i < NumPolys; i++) {
		mcOccluderPolygon *poly = &Polys[i];
		int numVerts = poly->NumVerts;
		int numPlanes = 0;
		if (count >= MAX_VOLUMES)
			break;
		float distance = poly->ActivateDistance;
		if (distance <= 1.0f)
			distance = DEFAULT_ACTIVATE_DISTANCE;
		if (poly->IsTouched(from, distance)) {
			Volumes[view][count].NumPlanes = 0;
			int numInFront = 0;
			for (int j = 0; j < numVerts; j++) {
				Vector3 toCamera;
				toCamera.Subtract(from, Polys[i].GetVert(j));
				if (direction.Dot(toCamera) > 0.0f)
					break;
				numInFront++;
			}
			if (numInFront == numVerts)
				continue;
			for (int k = 0; k < numVerts; k++) {
				int next = k == numVerts - 1 ? 0 : k + 1;
				Vector3 a = Polys[i].GetVert(k);
				Vector3 b = Polys[i].GetVert(next);
				if (a.y < LowestY && b.y < LowestY)
					continue;
				AddPlane(numPlanes, &Volumes[view][count], from, b, a);
				numPlanes++;
			}
			Volumes[view][count].Polygon = poly;
			Volumes[view][count].NumPlanes = numPlanes;
			count++;
		}
	}
	NumVolumes[view] = count;
}

// 10 variants: the exe counts from 1 and keeps the number of corners in memory during the first loop
// 0x0051F520
bool SphereTouchesPolygon(const Vector3 &center, float radius, int numVerts, const Vector3 *verts, const Vector4 &plane)
{
	enum { INSIDE = 1, EDGE = 0, BEFORE = -1, AFTER = -2 };	// where the center is, from each edge

	Vector3 normal(plane.x, plane.y, plane.z);
	int sides[4];
	bool inside = true;
	bool outside = true;
	float distance = center.x * plane.x + center.y * plane.y + center.z * plane.z - plane.w;
	if (distance < 0.0f)
		return false;
	if (distance > radius)
		return false;
	int *side = sides;
	for (int i = 0; i < numVerts; i++, side++) {
		const Vector3 &vert = verts[i];
		const Vector3 &next = verts[(i + 1) % numVerts];
		Vector3 toCenter;
		toCenter.Subtract(center, vert);
		Vector3 edge;
		edge.Subtract(next, vert);
		Vector3 inward;
		inward.Cross(normal, edge);
		if (toCenter.Dot(inward) >= 0.0f) {
			*side = INSIDE;
			outside = false;
		} else {
			*side = EDGE;
			inside = false;
			if (edge.Dot(toCenter) < 0.0f) {
				*side = BEFORE;
			} else {
				Vector3 fromNext;
				fromNext.Subtract(center, next);
				if (fromNext.Dot(edge) > 0.0f) {
					*side = AFTER;
				} else {
					// The height of the triangle of the edge and the center.
					float a = toCenter.Mag2();
					float b = fromNext.Mag2();
					float c = edge.Mag2();
					float height2 = (2.0f * (a + b) - c - (a - b) / c * (a - b)) * 0.25f;
					if (height2 > radius * radius)
						return false;
					return true;
				}
			}
		}
	}
	if (!inside && !outside) {
		int i;
		for (i = 0; i < numVerts; i++) {
			if (sides[i] == AFTER && sides[(i + 1) % numVerts] == BEFORE)
				break;
		}
		float distance2 = verts[(i + 1) % numVerts].Dist2(center);
		return radius * radius >= distance2;
	}
	Vector3 offset;
	offset.Subtract(center, verts[0]);
	if (fabsf(normal.Dot(offset)) > radius)
		return false;
	return true;
}
