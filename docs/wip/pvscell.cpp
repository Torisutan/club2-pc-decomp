// 24 variants: the exe keeps the count in another register (ebp) than the constant 0 (edi), which moves much of the rest.
// Round 11: a pointer to the volume (106 to 96 lines), poly or numVerts written out, numInFront at other places, other forms of the dot product.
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
			mcOccluderVolume *volume = &Volumes[view][count];
			volume->NumPlanes = 0;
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
				AddPlane(numPlanes, volume, from, b, a);
				numPlanes++;
			}
			volume->Polygon = poly;
			volume->NumPlanes = numPlanes;
			count++;
		}
	}
	NumVolumes[view] = count;
}

// 4 lines: in edge.Dot(toCenter) the exe loads toCenter.x and multiplies by edge.x, ours the other way round (y and z are right).
// The loop is right since verts[i] and verts[(i + 1) % numVerts] are written out each time; the last distance since it is Mag2(x, y, z) and <=.
// 45 variants in all. For the last 4 lines: Dot/DotProduct on either side, a sum in place, order and place of the vectors, Length2, the other dots.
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
	for (int i = 0; i < numVerts; i++) {
		Vector3 toCenter;
		toCenter.Subtract(center, verts[i]);
		Vector3 edge;
		edge.Subtract(verts[(i + 1) % numVerts], verts[i]);
		Vector3 inward;
		inward.Cross(normal, edge);
		if (toCenter.Dot(inward) >= 0.0f) {
			sides[i] = INSIDE;
			outside = false;
		} else {
			sides[i] = EDGE;
			inside = false;
			if (edge.Dot(toCenter) < 0.0f) {
				sides[i] = BEFORE;
			} else {
				Vector3 fromNext;
				fromNext.Subtract(center, verts[(i + 1) % numVerts]);
				if (fromNext.Dot(edge) > 0.0f) {
					sides[i] = AFTER;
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
		Vector3 toCorner;
		toCorner.Subtract(verts[(i + 1) % numVerts], center);
		return Mag2(toCorner.x, toCorner.y, toCorner.z) <= radius * radius;
	}
	Vector3 offset;
	offset.Subtract(center, verts[0]);
	if (fabsf(normal.DotProduct(offset)) > radius)
		return false;
	return true;
}
