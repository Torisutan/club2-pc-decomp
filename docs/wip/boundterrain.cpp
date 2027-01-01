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
		int sides = 0;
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

// 0x005C3F10: 10 variants, the right size. Retail clears start in the order z, y, x (Zero() or start.x = start.y = start.z = 0.0f was not
// tried: do that first) and uses other scratch registers from the loop over the polygons on. The counters have to be static in the file:
// as static members of the class they become "inc [mem]". IsMissed is only inlined with __forceinline.
bool phBoundTerrainOctree::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	NumSegmentTests++;
	intersection->Distance = maxDistance;
	Vector3 delta;
	delta.Subtract(segment->EndPos, segment->StartPos);
	Vector3 start(0.0f, 0.0f, 0.0f);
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
