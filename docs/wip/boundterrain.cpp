// Not exact yet, from src/age/ph/boundterrainoctree.cpp.

// 0x005C4890: only the order of the three squares differs (retail y, z, x). 14 variants, so leave it.
bool phBoundTerrainOctree::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	bool isHit = false;
	Vector3 delta;
	delta.Subtract(center, Offset);
	float reach = radius + Radius;
	if (delta.Mag2() <= reach * reach) {
		ClearPolyBits();
		BitState = 1;
		depth = 0.0f;
		if (Root->IsInside(center) || Root->IsTouched(center, radius))
			isHit = TestCellSphere(Root, center, radius, position, normal, depth);
	}
	return isHit;
}

// 0x005CA760: only the copy of matrixB.d differs, retail loads and stores z first.
bool phBoundTerrain::TestBoundTerrainPoly(phImpact *impact, phEdgeIntersection *intersectionsA, int *countA,
	phEdgeIntersection *intersectionsB, int *countB)
{
	const phBoundPolygonal *boundB = (const phBoundPolygonal *)impact->BoundB;
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &lastMatrixB = impact->LastMatrixB;
	bool unknown08 = impact->Unknown08;
	TestEdges(boundB, matrixB, intersectionsA, countA);
	Vector3 position;	// not set in the first case
	if (boundB->NumVertices <= 30) {
		TestSmallBound(boundB, matrixB, lastMatrixB, impact->Tolerance, intersectionsB, countB, position, unknown08);
	} else {
		position.Set(matrixB.d);
		boundB->TestBoundPolyPolyUseDot(this, &matrixB, &lastMatrixB, impact->MatrixA, &impact->LastMatrixA, impact->Tolerance,
			intersectionsB, countB, -FLT_MAX, &position, unknown08);
	}
	return *countA + *countB > 0;
}

// 0x005CD840, from src/age/ph/terraincell.cpp: 9 variants. Only the stack slots of tx and tz are swapped, and retail ends the inner test of
// tz with "jnp Z; jmp end", ours with "jp end; jmp Z".
phTerrainCell *phTerrainCell::FindNextCell(const phTerrainCell *cell, const Vector3 &direction, const Vector3 &inverse, const Vector3 &start)
{
	float half = MinSize * 0.5f;
	float tz, ty, tx;
	if (direction.x == 0.0f)
		tx = 2.0f;
	else if (direction.x > 0.0f)
		tx = (cell->Max.x - start.x) * inverse.x;
	else
		tx = (cell->Min.x - start.x) * inverse.x;
	if (direction.y == 0.0f)
		ty = 2.0f;
	else if (direction.y > 0.0f)
		ty = (cell->Max.y - start.y) * inverse.y;
	else
		ty = (cell->Min.y - start.y) * inverse.y;
	if (direction.z == 0.0f)
		tz = 2.0f;
	else if (direction.z > 0.0f)
		tz = (cell->Max.z - start.z) * inverse.z;
	else
		tz = (cell->Min.z - start.z) * inverse.z;

	Vector3 point;	// not set if the times are not numbers
	if (tx < ty) {
		if (tx < tz) {
			point.AddScaled(start, direction, tx);
			if (direction.x >= 0.0f)
				point.x += half;
			else
				point.x -= half;
		} else if (tz < ty) {
			point.AddScaled(start, direction, tz);
			if (direction.z >= 0.0f)
				point.z += half;
			else
				point.z -= half;
		}
	} else if (tz < ty) {
		point.AddScaled(start, direction, tz);
		if (direction.z >= 0.0f)
			point.z += half;
		else
			point.z -= half;
	} else {
		point.AddScaled(start, direction, ty);
		if (direction.y >= 0.0f)
			point.y += half;
		else
			point.y -= half;
	}
	if (!IsInside(point))
		return 0;
	return FindCell(point);
}

// 0x005C77C0: 10 variants. Only the scratch registers differ (eax, ecx, edx taken in another order) after TestAndSetBit. Needs ph/octree.h
// and ph/polygon.h.
bool phBoundTerrain::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	bool isHit = false;
	if (intersection && segment->Flag != 2) {
		intersection->Distance = maxDistance;
		FindCells(segment);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetBit(PolyBits, poly) &&
					Polygons[poly].TestSegmentDirected(Vertices, *segment, intersection, intersection->Distance)) {
					isHit = true;
					intersection->Index = poly;
				}
			}
		}
		if (isHit)
			return true;
	} else {
		phIntersection unused;
		FindCells(segment);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetBit(PolyBits, poly) && Polygons[poly].TestSegmentDirected(Vertices, *segment, &unused, maxDistance))
					return true;
			}
		}
	}
	return false;
}

// 0x005C79B0: 9 variants. Retail has this in ebx, poly in ebp and polys in ecx, ours ebp, ebx and eax; the stack is the same.
int phBoundTerrain::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	float inDistance = 2.0f;
	float outDistance = -1.0f;
	int count = 0;
	int i, j;
	phIntersection intersection;
	phIntersection unused;
	if (in && segment->Flag != 2) {
		FindCells(segment);
		for (i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetBit(PolyBits, poly) &&
					Polygons[poly].TestSegmentUndirected(Vertices, *segment, &intersection, inDistance, outDistance)) {
					count++;
					intersection.Index = poly;
					if (intersection.Distance <= inDistance && (intersection.IsFront || intersection.Distance < inDistance)) {
						*in = intersection;
						in->Index = poly;
						inDistance = intersection.Distance;
					}
					if (intersection.Distance >= outDistance && (!intersection.IsFront || intersection.Distance > outDistance)) {
						*out = intersection;
						out->Index = poly;
						outDistance = intersection.Distance;
					}
				}
			}
		}
		if (count > 2)
			count = 2;
		return count;
	} else {
		unused.Distance = -1.0f;
		FindCells(segment);
		for (i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetBit(PolyBits, poly) && Polygons[poly].TestSegmentDirected(Vertices, *segment, &unused, unused.Distance))
					return 1;
			}
		}
	}
	return 0;
}

// Needs vector/geometry.h.
// 0x005CA410: 10 variants. Only the stack slots of this and poly are swapped.
bool phBoundTerrain::TestSphere(const Vector3 &center, float radius, Vector3 &position, Vector3 &normal, float &depth) const
{
	bool isHit = false;
	Vector3 offset;
	offset.Subtract(center, Offset);
	float reach = radius + Radius;
	if (offset.Mag2() <= reach * reach) {
		depth = 0.0f;
		FindCells(center, radius);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (!TestAndSetBit(PolyBits, poly)) {
					const phPolygon *polygon = &Polygons[poly];
					int numVertices = polygon->GetNumVertices();
					Vector3 vertices[4];
					for (int k = 0; k < numVertices; k++)
						vertices[k].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
					Vector3 polygonNormal(polygon->Normal);
					Vector3 hitPosition;
					Vector3 hitNormal;
					int index;
					float hitDepth;
					if (FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, hitPosition, position, &index, hitNormal,
						&hitDepth) != 3) {
						if ((hitDepth > depth && (hitDepth < radius || depth > radius || depth == 0.0f)) ||
							(hitDepth > 0.0f && hitDepth < radius && depth > radius)) {
							depth = hitDepth;
							normal.Set(hitNormal);
							isHit = true;
						}
					}
				}
			}
		}
	}
	return isHit;
}

// From src/age/ph/boundterrainoctree.cpp. Needs ph/octree.h, ph/polygon.h and vector/geometry.h.
// 0x005C4290: 10 variants. The size, the code and the stack slots agree, the registers do not: retail has cell in ebp, this in esi, center in
// edi, normal in ebx and sides in ecx, ours cell in edi, this in ebp, center in esi and sides only in memory.
// Round 8: unsigned short sides, 282 lines of the comparison from 374; unsigned char 430.
bool phBoundTerrainOctree::TestCellSphere(const phTerrainCell *cell, const Vector3 &center, float radius, Vector3 &position,
	Vector3 &normal, float &depth) const
{
	bool isHit = false;
	if (!cell->Children) {
		for (int i = 0; i < (cell->Polys ? cell->Polys->NumPolys : 0); i++) {
			int poly = cell->Polys->Polys[i];
			if (!TestAndSetBit(PolyBits, poly)) {
				const phPolygon *polygon = &Polygons[poly];
				int numVertices = polygon->GetNumVertices();
				Vector3 vertices[4];
				for (int j = 0; j < numVertices; j++)
					vertices[j].Set(Vertices[Polygons[poly].GetVertexIndex(j)]);
				Vector3 polygonNormal(polygon->Normal);
				Vector3 hitPosition;
				Vector3 hitPolygonPosition;
				Vector3 hitNormal;
				int index;
				float hitDepth;
				if (FUN_0060db90(center, radius, vertices, numVertices, polygonNormal, hitPosition, hitPolygonPosition, &index, hitNormal,
					&hitDepth) != 3) {
					if ((hitDepth > depth && (hitDepth < radius || depth > radius || depth == 0.0f)) ||
						(hitDepth > 0.0f && hitDepth < radius && depth > radius)) {
						depth = hitDepth;
						normal.Set(hitNormal);
						position.Set(hitPolygonPosition);
						isHit = true;
					}
				}
			}
		}
	} else {
		unsigned short sides = 0;
		Vector3 middle(cell->Max);
		middle.Subtract(cell->Min);
		middle.AddScaled(cell->Min, middle, 0.5f);
		Vector3 high(center);
		high.AddScalar(radius);
		Vector3 low(center);
		low.AddScalar(-radius);
		// On which sides of the middle the sphere is.
		if (high.x >= middle.x)
			sides |= 0x20;
		if (low.x <= middle.x)
			sides |= 0x10;
		if (high.y >= middle.y)
			sides |= 0x08;
		if (low.y <= middle.y)
			sides |= 0x04;
		if (high.z >= middle.z)
			sides |= 0x01;
		if (low.z <= middle.z)
			sides |= 0x02;
		if ((sides & 0x16) == 0x16)
			isHit = TestCellSphere(cell->Children, center, radius, position, normal, depth);
		if ((sides & 0x26) == 0x26)
			isHit |= TestCellSphere(&cell->Children[1], center, radius, position, normal, depth);
		if ((sides & 0x1A) == 0x1A)
			isHit |= TestCellSphere(&cell->Children[2], center, radius, position, normal, depth);
		if ((sides & 0x2A) == 0x2A)
			isHit |= TestCellSphere(&cell->Children[3], center, radius, position, normal, depth);
		if ((sides & 0x15) == 0x15)
			isHit |= TestCellSphere(&cell->Children[4], center, radius, position, normal, depth);
		if ((sides & 0x25) == 0x25)
			isHit |= TestCellSphere(&cell->Children[5], center, radius, position, normal, depth);
		if ((sides & 0x19) == 0x19)
			isHit |= TestCellSphere(&cell->Children[6], center, radius, position, normal, depth);
		if ((sides & 0x29) == 0x29)
			isHit |= TestCellSphere(&cell->Children[7], center, radius, position, normal, depth);
	}
	return isHit;
}

// From src/age/ph/boundterrainoctree.cpp. Needs core/output.h, ph/octree.h and ph/polygon.h, and in phBoundTerrainOctree:
//   virtual bool TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const;
// Vector3 needs: float operator[](int axis) const { return (&x)[axis]; }
// Statistics that nothing reads. Our names.
static int NumHits;                      // 0x006CE1EC
static int NumPolyTests;                 // 0x006CE1F0
static int NumCellTests;                 // 0x006CE1F4
static int NumMisses;                    // 0x006CE1F8
static int NumSegmentTests;              // 0x006CE1FC

// Whether a segment is all on one side of a box. Our name.
static __forceinline bool IsMissed(const phSegment *segment, const Vector3 &min, const Vector3 &max)
{
	for (int i = 0; i < 3; i++) {
		if (segment->StartPos[i] < min[i] && segment->EndPos[i] < min[i] || segment->StartPos[i] > max[i] && segment->EndPos[i] > max[i])
			return true;
	}
	return false;
}

// 0x005C3F10: 11 variants, the right size. start.Zero() is right. Only scratch registers differ, all after TestAndSetBit (as in 0x005C77C0;
// perhaps one cause). The counters have to be static in the file: as static members of the class they become "inc [mem]". IsMissed is only
// inlined with __forceinline, which the original may not have had.
bool phBoundTerrainOctree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	NumSegmentTests++;
	intersection->Distance = maxDistance;
	Vector3 delta;
	delta.Subtract(segment->EndPos, segment->StartPos);
	Vector3 start;
	start.Zero();
	Vector3 inverse;
	inverse.Set(1.0f / delta.x, 1.0f / delta.y, 1.0f / delta.z);
	phTerrainCell *cell;
	if (Root->IsInside(segment->StartPos)) {
		cell = Root->FindCell(segment->StartPos);
		start.Set(segment->StartPos);
	} else {
		Vector3 normal;
		if (!Root->FindEntry(*segment, start, normal)) {
			NumMisses++;
			return false;
		}
		Vector3 point;
		point.AddScaled(start, normal, phTerrainCell::MinSize * 0.5f);
		cell = Root->FindCell(point);
	}
	if (!cell) {
		Errorf("phBoundTerrainOctree::TestProbe()- Can't find start cell");
		return false;
	}
	ClearPolyBits();
	BitState = 1;
	phTerrainCell *last = 0;
	bool isHit = false;
	do {
		NumCellTests++;
		bool isCellHit = false;
		if (!cell->Children && cell->Polys) {
			int numPolys = cell->Polys->NumPolys;
			if (numPolys && !IsMissed(segment, cell->Polys->Min, cell->Polys->Max)) {
				for (int i = 0; i < numPolys; i++) {
					NumPolyTests++;
					int poly = cell->Polys->Polys[i];
					if (!TestAndSetBit(PolyBits, poly)) {
						if (Polygons[poly].TestSegmentDirected(Vertices, *segment, intersection, intersection->Distance)) {
							NumHits++;
							intersection->Index = poly;
							isCellHit = true;
						}
					} else if (intersection->Index == poly && intersection->Distance <= 1.0f) {
						isCellHit = true;
					}
				}
				if (isCellHit) {
					isHit = true;
					if (cell->IsInside(intersection->Position))
						return true;
				}
			}
		}
		phTerrainCell *previous = last;
		last = cell;
		if (cell->IsInside(segment->EndPos))
			cell = 0;
		else
			cell = Root->FindNextCell(cell, delta, inverse, start);
		if (cell == last) {
			Errorf("phBoundTerrainOctree::TestProbe::Precision error (#2)");
			return false;
		}
		if (cell && cell == previous) {
			Errorf("phBoundTerrainOctree::TestProbe::Precision error (#3)");
			return false;
		}
	} while (cell);
	return isHit;
}

// 0x005C7190: 10 variants. Everything after the first four lines agrees. Retail computes center.z - radius, center.z + radius,
// center.x - radius and center.x + radius first, on the FPU stack, and scales them afterwards.
void phBoundTerrain::FindCells(const Vector3 &center, float radius) const
{
	ClearPolyBits();
	BitState = 1;
	float minX = center.x - radius;
	float maxX = center.x + radius;
	float minZ = center.z - radius;
	float maxZ = center.z + radius;
	minX -= Min.x;
	minX *= InvCellSize.x;
	maxX -= Min.x;
	maxX *= InvCellSize.x;
	minZ -= Min.z;
	minZ *= InvCellSize.z;
	maxZ -= Min.z;
	maxZ *= InvCellSize.z;
	if (minX >= NumColumns || maxX < 0.0f || minZ >= NumRows || maxZ < 0.0f || center.y - radius > Max.y || center.y + radius < Min.y) {
		NumCells = 0;
		BitState = 0;
		return;
	}
	int firstColumn = Clamp((int)minX, 0, NumColumns - 1);
	int lastColumn = Clamp((int)maxX, 0, NumColumns - 1);
	int firstRow = Clamp((int)minZ, 0, NumRows - 1);
	int lastRow = Clamp((int)maxZ, 0, NumRows - 1);
	int centerRow = (int)((center.z - Min.z) * InvCellSize.z);
	NumCells = 0;
	if (centerRow >= 0 && centerRow < NumRows) {
		int cell = NumColumns * centerRow + firstColumn;
		for (int column = firstColumn; column <= lastColumn; column++, cell++) {
			if (UnknownB4[cell] > 0)
				Cells[NumCells++] = cell;
		}
	}
	float z = center.z - Min.z - centerRow * (1.0f / InvCellSize.z);
	if (centerRow > 0) {
		float distance = z;
		for (int i = centerRow - 1; i >= firstRow; i--) {
			if (i > NumRows - 1) {
				distance += 1.0f / InvCellSize.z;
				continue;
			}
			float half = sqrtf(radius * radius - distance * distance);
			float x = center.x - Min.x;
			float right = (x + half) * InvCellSize.x;
			if (right < 0.0f)
				break;
			int last = (int)right;
			if (last >= NumColumns - 1)
				last = NumColumns - 1;
			int first = (int)((x - half) * InvCellSize.x);
			if (first <= 0)
				first = 0;
			int cell = NumColumns * i + first;
			for (int count = last - first; count >= 0; count--, cell++) {
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
			}
			distance += 1.0f / InvCellSize.z;
		}
	}
	if (centerRow < NumRows - 1) {
		for (int i = centerRow + 1; i <= lastRow; i++) {
			z -= 1.0f / InvCellSize.z;
			if (i < 0)
				continue;
			float half = sqrtf(radius * radius - z * z);
			float x = center.x - Min.x;
			float right = (x + half) * InvCellSize.x;
			if (right < 0.0f)
				break;
			int last = (int)right;
			if (last >= NumColumns - 1)
				last = NumColumns - 1;
			int first = (int)((x - half) * InvCellSize.x);
			if (first <= 0)
				first = 0;
			int cell = NumColumns * i + first;
			for (int count = last - first; count >= 0; count--, cell++) {
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
			}
		}
	}
	if (NumCells == 0)
		BitState = 0;
}

// 0x005C9120: 10 variants, the right size. Only scratch registers differ, from GetNumVertices() to the edge: retail takes ecx, edx, eax
// where ours takes eax, ecx, edx. An int index is worse. Needs ph/collisionprim.h, ph/octree.h and ph/polygon.h.
int phBoundTerrain::TestEdges(const phBoundPolygonal *other, const Matrix34 &otherMatrix, phEdgeIntersection *intersections, int *count) const
{
	float radius = other->Radius;
	float radius2 = radius * radius;
	int room = MaxIntersections;
	if (!Unknown8C) {
		*count = 0;
		return 0;
	}
	memset(EdgeBits, 0, (NumEdges + 7) >> 3);
	Vector3 center;
	center.Add(other->Offset, otherMatrix.d);
	FindCells(center, radius);
	for (int i = 0; i < NumCells; i++) {
		const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
		for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
			int poly = *polys++;
			if (!TestAndSetBit(PolyBits, poly)) {
				int numVertices = Polygons[poly].GetNumVertices();
				for (int k = numVertices - 1; k >= 0; k--) {
					unsigned short index = Polygons[poly].Edges[k];
					if (!TestAndSetBit(EdgeBits, index)) {
						const phPolyPair &edge = Edges[index];
						const Vector3 &start = Vertices[edge.Vertex1];
						const Vector3 &end = Vertices[edge.Vertex2];
						if (phCollisionPrim::SegmentSphereTest(center, radius2, start, end)) {
							phSegment segment;
							otherMatrix.UnTransform(start, segment.StartPos);
							otherMatrix.UnTransform(end, segment.EndPos);
							int numHits = other->FindIntersections(&segment, intersections, room > 1 ? intersections + 1 : 0);
							room -= numHits;
							for (int hit = numHits; hit; hit--, intersections++) {
								intersections->StartPos.Set(segment.StartPos);
								intersections->EndPos.Set(segment.EndPos);
								intersections->PolygonBound = other;
								intersections->Polygon = &other->Polygons[intersections->Index];
								intersections->Edge = index;
								intersections->EdgeBound = this;
								intersections->IsVertex = false;
								intersections->IsInterior = false;
								intersections->Vertex1 = edge.Vertex1;
								intersections->Vertex2 = edge.Vertex2;
								intersections->EdgeNormal = GetEdgeNormal(index, intersections->EdgeNormal);
							}
						}
					}
				}
			}
		}
	}
	*count = MaxIntersections - room;
	return *count;
}

// 0x005C7C80, 9 variants, the right size, frame and instruction count: it belongs after 0x005C79B0. TestImpactSphere is in slot 21 of
// the vtable. Differences: the order of the terms in Dot3x3, two scratch registers for Vertices, and the place of the store part =
// indexA near AddContact. Needs ph/octree.h, ph/polygon.h, vector/geometry.h and a declaration in boundterrain.h.
// 0x005C7C80
bool phBoundTerrain::TestImpactSphere(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBound *boundB = impact->BoundB;
	Vector3 positionB(matrixB.d);
	Vector3 movement;
	movement.Subtract(positionB, impact->LastMatrixB.d);
	Vector3 center(positionB);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		worldOffset.Dot3x3(boundB->Offset, matrixB);
		center.Add(positionB, worldOffset);
	}
	Vector3 start;
	start.Subtract(center, movement);
	float radius = Radius + boundB->Radius;
	if (center.Mag2() < radius * radius) {
		FindCells(center, boundB->Radius);
		for (int i = 0; i < NumCells; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0; j--) {
				int poly = *polys++;
				if (TestAndSetBit(PolyBits, poly))
					continue;
				const phPolygon &polygon = Polygons[poly];
				int numVertices = polygon.GetNumVertices();
				Vector3 vertices[4];
				for (int k = 0; k < numVertices; k++)
					vertices[k].Set(Vertices[polygon.GetVertexIndex(k)]);
				Vector3 position, spherePosition, normal;
				int part;
				float depth;
				float radius = boundB->Radius;
				int type = FUN_0060db90(center, radius, vertices, numVertices, polygon.Normal, spherePosition, position, &part, normal, &depth);
				if (type == 0) {
					normal.Negate();
					part = polygon.GetVertexIndex(part);
					type = phImpactContact::POINT_FACE;
				} else if (type == 1) {
					normal.Negate();
					part = polygon.Edges[part];
					type = phImpactContact::EDGE_EDGE;
				} else if (type == 2) {
					normal.Negate();
					part = poly;
					type = phImpactContact::FACE_POINT;
				} else {
					phSegment segment;
					phIntersection intersection;
					if (polygon.Normal.Dot(movement) < 0.0f) {
						segment.Set(start, center);
						if (!polygon.TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
							continue;
					} else {
						continue;
					}
					position.SubtractScaled(center, polygon.Normal, boundB->Radius);
					normal.Subtract(vertices[0], position);
					depth = normal.Dot(polygon.Normal);
					normal.Negate(polygon.Normal);
					part = poly;
					type = phImpactContact::FACE_POINT;
				}
				position.AddScaled(center, normal, boundB->Radius - depth * 0.5f);
				if (impact->AddContact(0, 1, position, position, normal, depth, type, part, 0, true, center, position)) {
					i = NumCells;
					break;
				}
			}
		}
	}
	impact->RemoveOpposite(movement);
	return impact->NumContacts > impact->NumOldContacts;
}

// From src/age/ph/boundterrainoctree.cpp, after 0x005C3570. Needs ph/octree.h, ph/polygon.h, vector/mathutil.h and vector/geometry.h.
// 0x005C3580, 7 variants, 2,400 of 2,384 bytes and 712 of 710 instructions, frame right: retail reads cell->Children before the length
// in the calls for the children, and the corner in eax and the depth pointer in ecx. 'unsigned short sides' gives the byte compares of
// retail; the draft of 0x005C4290 has it too.
// 0x005C3580
bool phBoundTerrainOctree::TestCellHotdog(const phTerrainCell *cell, const Vector3 &start, const Vector3 &end, const Vector3 &axis,
	float radius, float length, Vector3 &position, Vector3 &normal, float &depth, int *type) const
{
	bool isHit = false;
	if (!cell->Children) {
		float side = 0.0f;
		Vector3 hitNormal;
		hitNormal.Zero();
		Vector3 corner;
		corner.Zero();
		Vector3 next;
		next.Zero();
		Vector3 hitPosition;
		hitPosition.Zero();
		for (int i = 0; i < (cell->Polys ? cell->Polys->NumPolys : 0); i++) {
			int poly = cell->Polys->Polys[i];
			if (!TestAndSetBit(PolyBits, poly)) {
				int numVertices = Polygons[poly].GetNumVertices();
				Vector3 vertices[4];
				for (int j = 0; j < numVertices; j++)
					vertices[j].Set(Vertices[Polygons[poly].GetVertexIndex(j)]);
				for (int k = 0; k < numVertices; k++) {
					corner.Set(vertices[k]);
					next.Set(vertices[(k + 1) % numVertices]);
					int edgeType;
					float hitDepth;
					int result = FindImpactEdgeToShaft(start, end, corner, next, radius, &edgeType, &hitNormal, &hitDepth, &hitPosition,
						&side);
					if ((result == 1 || result == 0) && ((hitDepth > depth && (hitDepth < radius || depth > radius || depth == 0.0f)) ||
						(hitDepth > 0.0f && hitDepth < radius && depth > radius))) {
						depth = hitDepth;
						normal.Set(hitNormal);
						position.Set(hitPosition);
						isHit = true;
						*type = 1;
					} else if (result == 4) {
						const Vector3 *point = &start;
						Vector3 edge;
						edge.Subtract(next, corner);
						if (side != 0.0f)
							point = &end;
						float distance2 = FUN_00610790(corner, edge, *point);
						if (!(distance2 > radius * radius)) {
							hitDepth = radius - sqrtf(distance2);
							if ((hitDepth > depth && (hitDepth < radius || depth > radius || depth == 0.0f)) ||
								(hitDepth > 0.0f && hitDepth < radius && depth > radius)) {
								depth = hitDepth;
								normal.Set(hitNormal);
								position.Set(hitPosition);
								isHit = true;
								*type = side == 0.0f ? 0 : 2;
							}
						}
					}
				}
			}
		}
	} else {
		unsigned short sides = 0;
		Vector3 middle(cell->Max);
		middle.Subtract(cell->Min);
		middle.AddScaled(cell->Min, middle, 0.5f);
		Vector3 high;
		high.x = ::Max(start.x, end.x) + radius;
		high.y = ::Max(start.y, end.y) + radius;
		high.z = ::Max(start.z, end.z) + radius;
		Vector3 low;
		low.x = ::Min(start.x, end.x) - radius;
		low.y = ::Min(start.y, end.y) - radius;
		low.z = ::Min(start.z, end.z) - radius;
		// On which sides of the middle the hotdog is.
		if (high.x >= middle.x)
			sides |= 0x20;
		if (low.x <= middle.x)
			sides |= 0x10;
		if (high.y >= middle.y)
			sides |= 0x08;
		if (low.y <= middle.y)
			sides |= 0x04;
		if (high.z >= middle.z)
			sides |= 0x01;
		if (low.z <= middle.z)
			sides |= 0x02;
		if ((sides & 0x16) == 0x16)
			isHit = TestCellHotdog(cell->Children, start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x26) == 0x26)
			isHit |= TestCellHotdog(&cell->Children[1], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x1A) == 0x1A)
			isHit |= TestCellHotdog(&cell->Children[2], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x2A) == 0x2A)
			isHit |= TestCellHotdog(&cell->Children[3], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x15) == 0x15)
			isHit |= TestCellHotdog(&cell->Children[4], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x25) == 0x25)
			isHit |= TestCellHotdog(&cell->Children[5], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x19) == 0x19)
			isHit |= TestCellHotdog(&cell->Children[6], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x29) == 0x29)
			isHit |= TestCellHotdog(&cell->Children[7], start, end, axis, radius, length, position, normal, depth, type);
	}
	return isHit;
}

// From src/age/ph/boundterrainoctree.cpp, after 0x005C3580, with the headers of that one, ph/collisionprim.h with the declaration of
// SweptSphereToEdge (docs/wip/collisionprim.cpp) and phSegment::Set with a third parameter 'int flag = 0' (0x0046E9B0). 0x005C4950, 6
// variants, 2,320 of 2,352 bytes and 678 of 691 instructions, same blocks: retail keeps cell in ecx and loads it again, ours has it in
// ebp, and ours has one stack slot more.
// 0x005C4950
bool phBoundTerrainOctree::TestCellSweep(const phTerrainCell *cell, const Vector3 &start, const Vector3 &end, const Vector3 &axis,
	float radius, float length, Vector3 &position, Vector3 &normal, float &depth, int *type) const
{
	bool isHit = false;
	if (!cell->Children) {
		Vector3 direction(axis);
		Vector3 polygonNormal;
		polygonNormal.Zero();
		if (length > 0.0f)
			direction.Scale(axis, 1.0f / length);
		for (int i = 0; i < (cell->Polys ? cell->Polys->NumPolys : 0); i++) {
			int poly = cell->Polys->Polys[i];
			if (!TestAndSetBit(PolyBits, poly)) {
				polygonNormal.Set(Polygons[poly].Normal);
				Vector3 point;
				point.Subtract(start, Vertices[Polygons[poly].GetVertexIndex(0)]);
				float speed = direction.Dot(polygonNormal);
				if (speed < 0.0f) {
					float t = -(point.Dot(polygonNormal) / (speed * length));
					speed *= length;
					if (t > 0.0f && speed < 0.0f && t < 1.0f - radius / speed) {
						t = (1.0f - t - radius / speed) * length;
						if (t < length && t > depth) {
							point.AddScaled(start, direction, length - t);
							point.SubtractScaled(point, polygonNormal, radius * 1.01f);
							phSegment segment;
							segment.Set(point, end, 1);
							if (Polygons[poly].DetectSegmentDirected(Vertices, segment.StartPos, segment.EndPos)) {
								depth = t;
								position.SubtractScaled(point, polygonNormal, radius);
								normal.Set(polygonNormal);
								isHit = true;
							}
						}
					}
				}
				for (int j = Polygons[poly].GetNumVertices() - 1; j >= 0; j--) {
					int edge = Polygons[poly].Edges[j];
					Vector3 corner(Vertices[Edges[edge].Vertex1]);
					Vector3 side;
					side.Subtract(Vertices[Edges[edge].Vertex2], corner);
					Vector3 sweepEnd(start);
					sweepEnd.Add(axis);
					Vector3 normalBuffer;
					Vector3 edgeNormal(GetEdgeNormal(edge, normalBuffer));
					if (phCollisionPrim::SweptSphereToEdge(start, axis, sweepEnd, corner, side, radius, length, edgeNormal,
						GetEdgeCosine(edge), depth, position, normal))
						isHit = true;
				}
			}
		}
	} else {
		unsigned short sides = 0;
		Vector3 middle(cell->Max);
		middle.Subtract(cell->Min);
		middle.AddScaled(cell->Min, middle, 0.5f);
		Vector3 high;
		high.x = ::Max(start.x, end.x) + radius;
		high.y = ::Max(start.y, end.y) + radius;
		high.z = ::Max(start.z, end.z) + radius;
		Vector3 low;
		low.x = ::Min(start.x, end.x) - radius;
		low.y = ::Min(start.y, end.y) - radius;
		low.z = ::Min(start.z, end.z) - radius;
		// On which sides of the middle the sphere moves.
		if (high.x >= middle.x)
			sides |= 0x20;
		if (low.x <= middle.x)
			sides |= 0x10;
		if (high.y >= middle.y)
			sides |= 0x08;
		if (low.y <= middle.y)
			sides |= 0x04;
		if (high.z >= middle.z)
			sides |= 0x01;
		if (low.z <= middle.z)
			sides |= 0x02;
		if ((sides & 0x16) == 0x16)
			isHit = TestCellSweep(cell->Children, start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x26) == 0x26)
			isHit |= TestCellSweep(&cell->Children[1], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x1A) == 0x1A)
			isHit |= TestCellSweep(&cell->Children[2], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x2A) == 0x2A)
			isHit |= TestCellSweep(&cell->Children[3], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x15) == 0x15)
			isHit |= TestCellSweep(&cell->Children[4], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x25) == 0x25)
			isHit |= TestCellSweep(&cell->Children[5], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x19) == 0x19)
			isHit |= TestCellSweep(&cell->Children[6], start, end, axis, radius, length, position, normal, depth, type);
		if ((sides & 0x29) == 0x29)
			isHit |= TestCellSweep(&cell->Children[7], start, end, axis, radius, length, position, normal, depth, type);
	}
	return isHit;
}

// 0x005C6870, 5 variants, 2,336 of 2,304 bytes and 668 of 644 instructions, frame right: it belongs after 0x005C6830. All blocks are
// there. Open: retail does not turn the last four loops round (they end in jmp), keeps the cell of the first four in ecx after a copy,
// and keeps the length and time along x on the FPU stack. UnknownA8[0] is the number of cells.
// 0x005C6870
void phBoundTerrain::FindCells(float startX, float startZ, float endX, float endZ) const
{
	float dx = endX - startX;
	NumCells = 0;
	float dz = endZ - startZ;
	float tx = dx;
	float tz = dz;
	float first = 0.0f;
	float last = 1.0f;
	if (tx == 0.0f) {
		if (startX > Max.x || startX < Min.x)
			return;
	} else {
		float inv = 1.0f / tx;
		tx = (Max.x - startX) * inv;
		if (startX < endX) {
			if (tx < 0.0f)
				return;
			if (tx <= 1.0f)
				last = tx;
			tx = (Min.x - startX) * inv;
			if (tx > 1.0f)
				return;
			if (tx >= 0.0f)
				first = tx;
		} else {
			if (tx > 1.0f)
				return;
			if (tx >= 0.0f)
				first = tx;
			tx = (Min.x - startX) * inv;
			if (tx < 0.0f)
				return;
			if (tx <= 1.0f)
				last = tx;
		}
		if (first > last)
			return;
	}
	if (tz == 0.0f) {
		if (startZ > Max.z || startZ < Min.z)
			return;
	} else {
		float inv = 1.0f / tz;
		tz = (Max.z - startZ) * inv;
		if (startZ < endZ) {
			if (tz < 0.0f)
				return;
			if (tz <= 1.0f && tz < last)
				last = tz;
			tz = (Min.z - startZ) * inv;
			if (tz > 1.0f)
				return;
			if (tz >= 0.0f && tz > first)
				first = tz;
		} else {
			if (tz > 1.0f)
				return;
			if (tz >= 0.0f && tz > first)
				first = tz;
			tz = (Min.z - startZ) * inv;
			if (tz < 0.0f)
				return;
			if (tz <= 1.0f && tz < last)
				last = tz;
		}
	}
	if (first > last)
		return;
	if (first > 0.0f)
		first += 0.0001f;
	if (last < 1.0f)
		last -= 0.0001f;
	// The part over the grid, in cells.
	float x0 = (dx * first + startX - Min.x) * InvCellSize.x;
	float x1 = (dx * last + startX - Min.x) * InvCellSize.x;
	float z0 = (dz * first + startZ - Min.z) * InvCellSize.z;
	float z1 = (dz * last + startZ - Min.z) * InvCellSize.z;
	bool isRowUp = endZ > startZ;
	bool isColumnUp = endX > startX;
	int maxColumn = NumColumns - 1;
	int firstColumn = (int)x0;
	int column = Clamp(firstColumn, 0, maxColumn);
	int maxRow = NumRows - 1;
	int firstRow = (int)z0;
	int row = Clamp(firstRow, 0, maxRow);
	tx = x1 - x0;
	tz = z1 - z0;
	if (firstColumn == (int)x1) {
		int cell = NumColumns * row + column;
		if (isRowUp) {
			do {
				if (cell >= UnknownA8[0] || cell < 0)
					return;
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
				row++;
				cell += NumColumns;
			} while (row < z1);
		} else {
			do {
				if (cell >= UnknownA8[0] || cell < 0)
					return;
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
				row--;
				cell -= NumColumns;
			} while (row > z1 - 1.0f);
		}
	} else if (firstRow == (int)z1) {
		int cell = NumColumns * row + column;
		if (isColumnUp) {
			do {
				if (cell >= UnknownA8[0] || cell < 0)
					return;
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
				column++;
				cell++;
			} while (column < x1);
		} else {
			do {
				if (cell >= UnknownA8[0] || cell < 0)
					return;
				if (UnknownB4[cell] > 0)
					Cells[NumCells++] = cell;
				column--;
				cell--;
			} while (column > x1 - 1.0f);
		}
	} else if (isRowUp) {
		if (isColumnUp) {
			for (;;) {
				int cell = NumColumns * row + column;
				if (cell < UnknownA8[0] && cell >= 0) {
					if (UnknownB4[cell] > 0)
						Cells[NumCells++] = cell;
					float nextX = ((column + 1) - x0) / tx;
					float nextZ = ((row + 1) - z0) / tz;
					if (nextX > 1.0f && nextZ > 1.0f)
						return;
					if (nextX < nextZ)
						column++;
					else
						row++;
				} else {
					return;
				}
			}
		} else {
			for (;;) {
				int cell = NumColumns * row + column;
				if (cell < UnknownA8[0] && cell >= 0) {
					if (UnknownB4[cell] > 0)
						Cells[NumCells++] = cell;
					float nextX = (column - x0) / tx;
					float nextZ = ((row + 1) - z0) / tz;
					if (nextX > 1.0f && nextZ > 1.0f)
						return;
					if (nextX < nextZ)
						column--;
					else
						row++;
				} else {
					return;
				}
			}
		}
	} else {
		if (isColumnUp) {
			for (;;) {
				int cell = NumColumns * row + column;
				if (cell < UnknownA8[0] && cell >= 0) {
					if (UnknownB4[cell] > 0)
						Cells[NumCells++] = cell;
					float nextX = ((column + 1) - x0) / tx;
					float nextZ = (row - z0) / tz;
					if (nextX > 1.0f && nextZ > 1.0f)
						return;
					if (nextX < nextZ)
						column++;
					else
						row--;
				} else {
					return;
				}
			}
		} else {
			for (;;) {
				int cell = NumColumns * row + column;
				if (cell < UnknownA8[0] && cell >= 0) {
					if (UnknownB4[cell] > 0)
						Cells[NumCells++] = cell;
					float nextX = (column - x0) / tx;
					float nextZ = (row - z0) / tz;
					if (nextX > 1.0f && nextZ > 1.0f)
						return;
					if (nextX < nextZ)
						column--;
					else
						row--;
				} else {
					return;
				}
			}
		}
	}
}

// 0x005C8250, 10 variants, the right size (3,792 bytes) and frame, 965 of 969 instructions. TestImpactHotdog is in slot 22 of the
// vtable. Open: retail keeps the two offsets of the corner numbers in the polygon (corner k and the next one) from the loop over the
// edges to the place where the corner is stored in index, ours computes them again; and the order of some stack slots. Needs
// ph/octree.h, ph/polygon.h, vector/geometry.h, float.h, phSegment::Set with a flag as third parameter and a declaration in
// boundterrain.h.
// 0x005C8250
bool phBoundTerrain::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const phBoundHotdog *boundB = (const phBoundHotdog *)impact->BoundB;
	const Matrix34 &matrixA = *impact->MatrixA;
	Vector3 positionB(matrixB.d);
	Vector3 axes[2];
	axes[1].Set(matrixB.b);
	axes[0].Negate(axes[1]);
	Vector3 center(positionB);
	if (boundB->IsOffset) {
		Vector3 worldOffset;
		worldOffset.Dot3x3(boundB->Offset, matrixB);
		center.Add(positionB, worldOffset);
	}
	float halfLength = boundB->GetLength() * 0.5f;
	Vector3 ends[2];
	int i;
	for (i = 0; i < 2; i++) {
		ends[i].Scale(axes[i], halfLength);
		ends[i].Add(center);
	}
	Vector3 movement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, positionB, movement);
	float radius = boundB->GetHotdogRadius();
	Vector3 normal(0.0f, 0.0f, 0.0f);
	Vector3 position(0.0f, 0.0f, 0.0f);
	int index = 0;
	{
		Vector3 start;
		start.Subtract(center, movement);
		Vector3 middle;
		middle.AddScaled(start, movement, 0.5f);
		FindCells(middle, movement.Mag() * 0.5f + radius + halfLength);
	}
	bool isFull = false;
	for (i = 0; i < NumCells && !isFull; i++) {
		const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
		for (int j = UnknownB4[Cells[i]] - 1; j >= 0 && !isFull; j--) {
			int poly = *polys++;
			if (TestAndSetBit(PolyBits, poly))
				continue;
			int numVertices = Polygons[poly].GetNumVertices();
			float depth;
			Vector3 end;
			phIntersection intersection;
			int k;
			Vector3 offset;
			phSegment segment;
			Vector3 vertices[4];
			{
				for (k = 0; k < numVertices; k++)
					vertices[k].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
				Vector3 polygonNormal(Polygons[poly].Normal);
				for (k = 0; k < 2 && !isFull; k++) {
					end.Set(ends[k]);
					Vector3 spherePosition;
					int type = FUN_0060db90(ends[k], radius, vertices, numVertices, polygonNormal, spherePosition, position, &index,
						normal, &depth);
					if (type == 0) {
						normal.Negate();
						offset.Subtract(position, end);
						if (offset.Dot(axes[k]) < 0.0f)
							continue;
						type = phImpactContact::POINT_FACE;
						index = Polygons[poly].GetVertexIndex(index);
					} else if (type == 1) {
						normal.Negate();
						offset.Subtract(position, end);
						if (offset.Dot(axes[k]) < 0.0f)
							continue;
						type = phImpactContact::EDGE_EDGE;
						index = Polygons[poly].Edges[index];
					} else if (type == 2) {
						normal.Negate();
						type = phImpactContact::FACE_POINT;
						index = poly;
					} else {
						if (!(polygonNormal.Dot(movement) < 0.0f))
							continue;
						Vector3 lastEnd;
						lastEnd.Subtract(end, movement);
						segment.Set(lastEnd, end);
						if (!Polygons[poly].TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
							continue;
						position.SubtractScaled(end, polygonNormal, radius);
						normal.Subtract(vertices[0], position);
						depth = polygonNormal.Dot(normal);
						position.AddScaled(polygonNormal, depth * 0.5f);
						normal.Negate(polygonNormal);
						type = phImpactContact::FACE_POINT;
						index = poly;
					}
					if (impact->AddContact(0, 1, position, position, normal, depth, type, index, k, true, end, position))
						isFull = true;
				}
			}
			for (k = 0; k < numVertices && !isFull; k++) {
				vertices[0].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
				int next = (k + 1) % numVertices;
				vertices[1].Set(Vertices[Polygons[poly].GetVertexIndex(next)]);
				Vector3 hitPosition;
				float t;
				int type = FindImpactEdgeToShaft(ends[0], ends[1], vertices[0], vertices[1], radius, &index, &normal, &depth, &hitPosition, &t);
				if (type == 0) {
					type = phImpactContact::POINT_FACE;
					index = Polygons[poly].GetVertexIndex(index == 1 ? k : next);
				} else if (type == 1) {
					index = Polygons[poly].Edges[k];
					type = phImpactContact::EDGE_EDGE;
				} else {
					continue;
				}
				normal.Negate();
				position.AddScaled(hitPosition, normal, radius - depth * 0.5f);
				if (impact->AddContact(0, 2, position, position, normal, depth, type, index, 2, true, end, matrixB.b))
					isFull = true;
			}
			segment.Set(ends[0], ends[1], 1);
			if (!isFull && Polygons[poly].TestSegmentUndirected(Vertices, segment, &intersection, 2.0f, -2.0f)) {
				Vector3 direction;
				direction.Subtract(ends[1], ends[0]);
				float minDistance2 = FLT_MAX;
				bool isFound = false;
				bool isAhead = false;
				float movement2 = movement.Mag2();
				int numEdges = Polygons[poly].GetNumVertices();
				for (k = 0; k < numEdges; k++) {
					vertices[0].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
					offset.Subtract(Vertices[Polygons[poly].GetVertexIndex((k + 1) % numEdges)], vertices[0]);
					float t1, t2;
					FUN_006114c0(vertices[0], offset, ends[0], direction, &t1, &t2);
					vertices[0].AddScaled(offset, t1);
					offset.AddScaled(ends[0], direction, t2);
					offset.Subtract(vertices[0]);
					depth = offset.Mag2();
					if (isAhead && depth > movement2)
						continue;
					if (depth < minDistance2) {
						minDistance2 = depth;
						normal.Set(offset);
						position.Set(vertices[0]);
						isFound = true;
						if (depth < movement2 && offset.Dot(movement) > 0.0f)
							isAhead = true;
					}
				}
				if (isFound) {
					depth = normal.Mag();
					normal.Scale(1.0f / depth);
					depth += radius;
					position.AddScaled(normal, depth * 0.5f);
					if (impact->AddContact(0, 2, position, position, normal, depth, phImpactContact::EDGE_EDGE, index, 2, true, end, matrixB.b))
						isFull = true;
				}
			}
		}
	}
	impact->RemoveOpposite(movement);
	return impact->NumContacts > impact->NumOldContacts;
}

// 0x005C94E0, 10 variants, 3,904 of 3,888 bytes, 1,317 of 1,315 instructions: the same code as 0x005BE090 in boundquadtree.cpp with the
// cells of the terrain. Open: retail has numVertices in esi at the start and numPoints on the stack, the order of the terms in the
// first sums of Transform and in the three products offset * normal, scratch registers of TestAndSetBit. Needs ph/octree.h,
// ph/polygon.h, vector/vector4.h and malloc.h.
// What was found for an edge of the small bound. Our names.
struct phEdgeHit {
	unsigned short InPolygon;            // 0xffff if there is none
	unsigned short OutPolygon;
	float InDistance;
	float OutDistance;
	float InDepth;
	float OutDepth;
};

// The same for a corner on its way from the last frame.
struct phCornerHit {
	unsigned short Polygon;
	float Distance;
	float Depth;
	Vector3 Start;
};

inline int HasOppositeSign(const float &a, const float &b) { return (*(const int *)&a ^ *(const int *)&b) & 0x80000000; }

void BackupDispByPenetration(Vector3 &start, const Vector3 &end, float penetration);

// 0x005C94E0
void phBoundTerrain::TestSmallBound(const phBoundPolygonal *bound, const Matrix34 &matrix, const Matrix34 &lastMatrix, float margin,
	phEdgeIntersection *intersections, int *count, Vector3 &position, bool useLast) const
{
	int numVertices = bound->NumVertices;
	phEdgeHit *edgeHits = (phEdgeHit *)_alloca(bound->NumEdges * sizeof(phEdgeHit));
	int numPoints = (numVertices + 3) & ~3;
	float *dots = (float *)_alloca(numPoints * sizeof(float));
	Vector4 *points = (Vector4 *)_alloca(numPoints * sizeof(Vector4));
	int numCorners;
	phCornerHit *cornerHits;
	if (useLast) {
		numCorners = numVertices;
		cornerHits = (phCornerHit *)_alloca(numVertices * sizeof(phCornerHit));
	} else {
		numCorners = 0;
		cornerHits = 0;
	}
	int i;
	for (i = bound->NumEdges - 1; i >= 0; i--) {
		edgeHits[i].InPolygon = 0xffff;
		edgeHits[i].OutPolygon = 0xffff;
		edgeHits[i].InDistance = 2.0f;
		edgeHits[i].OutDistance = -1.0f;
	}
	matrix.Transform4(bound->Vertices, points, numPoints);
	for (i = numCorners - 1; i >= 0; i--) {
		cornerHits[i].Polygon = 0xffff;
		cornerHits[i].Distance = 2.0f;
		lastMatrix.Transform(bound->Vertices[i], cornerHits[i].Start);
	}

	Vector3 center;
	bound->GetWorldOffset(matrix, center);
	FindCells(center, bound->GetRadius());
	for (int c = 0; c < NumCells; c++) {
		const unsigned short *polys = &UnknownB8[UnknownB0[Cells[c]]];
		for (int j = UnknownB4[Cells[c]] - 1; j >= 0; j--) {
			int index = *polys++;
			if (TestAndSetBit(PolyBits, index))
				continue;
			const phPolygon &polygon = Polygons[index];
			Vector4 corner;
			corner.Set(Vertices[polygon.GetVertexIndex(0)], 0.0f);
			Vector4 normal;
			normal.Set(polygon.Normal, 0.0f);
			Vector3 offset;
			i = numVertices - 1;
			do {
				offset.Subtract((const Vector3 &)points[i], (const Vector3 &)corner);
				dots[i] = offset.Dot((const Vector3 &)normal);
				i--;
			} while (i >= 0);
			for (i = numCorners - 1; i >= 0; i--) {
				if (dots[i] < 0.0f) {
					phCornerHit &hit = cornerHits[i];
					offset.Subtract(hit.Start, (const Vector3 &)corner);
					float dot = offset.Dot((const Vector3 &)normal);
					if (!(dot > 0.0f)) {
						if (dot <= margin * -1.5f)
							continue;
						BackupDispByPenetration(hit.Start, (const Vector3 &)points[i], margin);
						offset.Subtract(hit.Start, (const Vector3 &)corner);
						dot = offset.Dot((const Vector3 &)normal);
					}
					if (dot > 0.0f) {
						float t = dot / (dot - dots[i]);
						if (t < hit.Distance && polygon.DetectSegmentDirected(Vertices, hit.Start, (const Vector3 &)points[i])) {
							hit.Distance = t;
							hit.Polygon = index;
							hit.Depth = -dots[i];
						}
					}
				}
			}
			for (i = bound->NumEdges - 1; i >= 0; i--) {
				int vertex1 = bound->Edges[i].Vertex1;
				int vertex2 = bound->Edges[i].Vertex2;
				if (HasOppositeSign(dots[vertex2], dots[vertex1])) {
					phEdgeHit &hit = edgeHits[i];
					float t = dots[vertex1] / (dots[vertex1] - dots[vertex2]);
					if ((t > hit.OutDistance || t < hit.InDistance)
						&& polygon.DetectSegmentUndirected(Vertices, (const Vector3 &)points[vertex1], (const Vector3 &)points[vertex2])) {
						if (t <= hit.InDistance && (dots[vertex1] > 0.0f || t < hit.InDistance)) {
							hit.InPolygon = index;
							hit.InDistance = t;
							if (dots[vertex1] > 0.0f)
								hit.InDepth = -dots[vertex2];
							else
								hit.InDepth = dots[vertex1];
						}
						if (t >= hit.OutDistance && (dots[vertex1] < 0.0f || t > hit.OutDistance)) {
							hit.OutPolygon = index;
							hit.OutDistance = t;
							if (dots[vertex1] > 0.0f)
								hit.OutDepth = -dots[vertex2];
							else
								hit.OutDepth = dots[vertex1];
						}
					}
				}
			}
		}
	}

	int numHits = 0;
	for (i = 0; i < numCorners; i++) {
		if (cornerHits[i].Polygon != 0xffff) {
			numHits++;
			intersections->Distance = cornerHits[i].Distance;
			intersections->Depth = cornerHits[i].Depth;
			intersections->IsFront = true;
			intersections->StartPos.Set(cornerHits[i].Start);
			intersections->EndPos.Set((const Vector3 &)points[i]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = cornerHits[i].Polygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = true;
			intersections->IsInterior = false;
			intersections->Vertex1 = -1;
			intersections->Vertex2 = i;
			intersections++;
		}
	}
	for (i = 0; i < bound->NumEdges; i++) {
		const phEdgeHit &hit = edgeHits[i];
		if (hit.InPolygon != 0xffff) {
			numHits++;
			intersections->Distance = hit.InDistance;
			if (hit.InDepth <= 0.0f) {
				intersections->Depth = -hit.InDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.InDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.InPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
		if (hit.OutPolygon != 0xffff && hit.OutPolygon != hit.InPolygon) {
			numHits++;
			intersections->Distance = hit.OutDistance;
			if (hit.OutDepth <= 0.0f) {
				intersections->Depth = -hit.OutDepth;
				intersections->IsFront = false;
			} else {
				intersections->Depth = hit.OutDepth;
				intersections->IsFront = true;
			}
			const phPolyPair &pair = bound->Edges[i];
			intersections->StartPos.Set((const Vector3 &)points[pair.Vertex1]);
			intersections->EndPos.Set((const Vector3 &)points[pair.Vertex2]);
			intersections->Position.Lerp(intersections->Distance, intersections->StartPos, intersections->EndPos);
			intersections->PolygonBound = this;
			intersections->Index = hit.OutPolygon;
			intersections->Polygon = &Polygons[intersections->Index];
			intersections->Normal = intersections->Polygon->Normal;
			intersections->Edge = i;
			intersections->EdgeBound = bound;
			intersections->IsVertex = false;
			intersections->IsInterior = false;
			intersections->Vertex1 = pair.Vertex1;
			intersections->Vertex2 = pair.Vertex2;
			intersections->EdgeNormal = bound->GetEdgeNormal(i);
			intersections->EdgeNormal.Dot3x3(matrix);
			intersections++;
		}
	}
	*count = numHits;
}

// 0x005C5630, 5 variants, the right size (4,064 bytes), 1,038 of 1,043 instructions, frame 8 bytes too small: the same code as
// 0x005C8250 in the space of the terrain, slot 22 of the vtable of phBoundTerrain6. Open: the offsets of the corner numbers as in
// 0x005C8250; the order of the terms in the turned vectors; offset.x is stored at the start, retail keeps it on the FPU stack. Needs
// the same includes as 0x005C8250, vector/mathutil.h and a declaration in boundterrain.h.
// 0x005C5630
bool phBoundTerrain6::TestImpactHotdog(phImpact *impact)
{
	const Matrix34 &matrixB = *impact->MatrixB;
	const Matrix34 &matrixA = *impact->MatrixA;
	const phBoundHotdog *boundB = (const phBoundHotdog *)impact->BoundB;
	// Everything here is in the space of the terrain.
	Vector3 axes[2];
	axes[1].Dot3x3Transpose(matrixB.b, matrixA);
	axes[0].Negate(axes[1]);
	Vector3 worldOffset(matrixB.d);
	worldOffset.Subtract(matrixA.d);
	Vector3 worldCenter(worldOffset);
	if (boundB->IsOffset) {
		Vector3 boundOffset;
		boundOffset.Dot3x3(boundB->Offset, matrixB);
		worldCenter.Add(worldOffset, boundOffset);
	}
	Vector3 center;
	center.Dot3x3Transpose(worldCenter, matrixA);
	float halfLength = boundB->GetLength() * 0.5f;
	Vector3 ends[2];
	int i;
	for (i = 0; i < 2; i++) {
		ends[i].Scale(axes[i], halfLength);
		ends[i].Add(center);
	}
	Vector3 worldMovement;
	FUN_0060f2b0(matrixA, impact->LastMatrixA, impact->LastMatrixB, worldOffset, worldMovement);
	float radius = boundB->GetHotdogRadius();
	Vector3 movement;
	movement.Dot3x3Transpose(worldMovement, matrixA);
	Vector3 offset;
	offset.Subtract(center, movement);
	float minMag2 = ::Min(center.Mag2(), offset.Mag2());
	float reach = radius + Radius + halfLength;
	if (minMag2 <= reach * reach) {
		Vector3 middle;
		middle.AddScaled(offset, movement, 0.5f);
		Vector3 normal(0.0f, 1.0f, 0.0f);
		Vector3 position(0.0f, 0.0f, 0.0f);
		int index = 0;
		float movement2 = movement.Mag2();
		FindCells(middle, sqrtf(movement2) * 0.5f + radius + halfLength);
		bool isFull = false;
		for (i = 0; i < NumCells && !isFull; i++) {
			const unsigned short *polys = &UnknownB8[UnknownB0[Cells[i]]];
			for (int j = UnknownB4[Cells[i]] - 1; j >= 0 && !isFull; j--) {
				int poly = *polys++;
				if (TestAndSetBit(PolyBits, poly))
					continue;
				int numVertices = Polygons[poly].GetNumVertices();
				float depth;
				Vector3 end;
				phIntersection intersection;
				int k;
				phSegment segment;
				Vector3 vertices[4];
				{
					for (k = 0; k < numVertices; k++)
						vertices[k].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
					Vector3 polygonNormal(Polygons[poly].Normal);
					for (k = 0; k < 2 && !isFull; k++) {
						end.Set(ends[k]);
						Vector3 spherePosition;
						int type = FUN_0060db90(ends[k], radius, vertices, numVertices, polygonNormal, spherePosition, position, &index,
							normal, &depth);
						if (type == 0) {
							offset.Subtract(position, end);
							if (offset.Dot(axes[k]) < 0.0f)
								continue;
							type = phImpactContact::POINT_FACE;
							index = Polygons[poly].GetVertexIndex(index);
						} else if (type == 1) {
							offset.Subtract(position, end);
							if (offset.Dot(axes[k]) < 0.0f)
								continue;
							type = phImpactContact::EDGE_EDGE;
							index = Polygons[poly].Edges[index];
						} else if (type == 2) {
							type = phImpactContact::FACE_POINT;
							index = poly;
						} else {
							if (!(polygonNormal.Dot(movement) < 0.0f))
								continue;
							Vector3 lastEnd;
							lastEnd.Subtract(end, movement);
							segment.Set(lastEnd, end);
							if (!Polygons[poly].TestSegmentDirected(Vertices, segment, &intersection, 2.0f))
								continue;
							position.SubtractScaled(end, polygonNormal, radius);
							normal.Subtract(vertices[0], position);
							depth = polygonNormal.Dot(normal);
							position.AddScaled(polygonNormal, depth * 0.5f);
							normal.Set(polygonNormal);
							type = phImpactContact::FACE_POINT;
							index = poly;
						}
						isFull = impact->AddContact(0, 1, position, position, normal, depth, type, index, k, true, end, position);
					}
				}
				for (k = 0; k < numVertices && !isFull; k++) {
					vertices[0].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
					int next = (k + 1) % numVertices;
					vertices[1].Set(Vertices[Polygons[poly].GetVertexIndex(next)]);
					Vector3 hitPosition;
					float t;
					int type = FindImpactEdgeToShaft(ends[0], ends[1], vertices[0], vertices[1], radius, &index, &normal, &depth, &hitPosition, &t);
					if (type == 0) {
						type = phImpactContact::POINT_FACE;
						index = Polygons[poly].GetVertexIndex(index == 1 ? k : next);
					} else if (type == 1) {
						index = Polygons[poly].Edges[k];
						type = phImpactContact::EDGE_EDGE;
					} else {
						continue;
					}
					position.SubtractScaled(hitPosition, normal, radius - depth * 0.5f);
					isFull = impact->AddContact(0, 2, position, position, normal, depth, type, index, 2, true, matrixB.d, axes[1]);
				}
				segment.Set(ends[0], ends[1], 1);
				if (!isFull && Polygons[poly].TestSegmentUndirected(Vertices, segment, &intersection, 2.0f, -2.0f)) {
					Vector3 direction;
					direction.Subtract(ends[1], ends[0]);
					float minDistance2 = FLT_MAX;
					bool isFound = false;
					bool isAhead = false;
					float maxDistance2 = movement2;
					int numEdges = Polygons[poly].GetNumVertices();
					for (k = 0; k < numEdges; k++) {
						vertices[0].Set(Vertices[Polygons[poly].GetVertexIndex(k)]);
						offset.Subtract(Vertices[Polygons[poly].GetVertexIndex((k + 1) % numEdges)], vertices[0]);
						float t1, t2;
						FUN_006114c0(vertices[0], offset, ends[0], direction, &t1, &t2);
						vertices[0].AddScaled(offset, t1);
						offset.AddScaled(ends[0], direction, t2);
						offset.Subtract(vertices[0]);
						depth = offset.Mag2();
						if (isAhead && depth > maxDistance2)
							continue;
						if (depth < minDistance2) {
							minDistance2 = depth;
							normal.Set(offset);
							position.Set(vertices[0]);
							isFound = true;
							if (depth < maxDistance2 && offset.Dot(movement) > 0.0f)
								isAhead = true;
						}
					}
					if (isFound) {
						depth = normal.Mag();
						normal.Scale(1.0f / depth);
						depth += radius;
						position.AddScaled(normal, depth * 0.5f);
						normal.Negate();
						isFull = impact->AddContact(0, 2, position, position, normal, depth, phImpactContact::EDGE_EDGE, index, 2, true, matrixB.d, axes[1]);
					}
				}
			}
		}
		impact->RemoveOpposite(worldMovement);
	}
	return impact->NumContacts > impact->NumOldContacts;
}
