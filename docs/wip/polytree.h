// Not exact yet, from src/age/ph/polytree.h. Needs ph/intersection.h and ph/polygon.h there.

// 10 variants. Only the registers differ: retail has cell in ebp and spills this, ours has segment in ebp and spills cell.
// Round 11 (13 variants): a while loop, references to the segment, its start or the polygon: no change; the last test as an inline function:
// 180 to 225 lines of the comparison (now 155). FindFirstCell and FindPolys come out exact for both trees once this and TestSegments are in src/.
// 0x005C0150, 0x005C2970
template <class Cell> bool phPolytree<Cell>::TestSegment(const phSegment *segment, phIntersection *intersection, float maxDistance) const
{
	bool isHit = false;
	Cell::SegmentStart.Set(segment->StartPos);
	Cell::SegmentEnd.Set(segment->EndPos);
	Cell::PolyIndices = PolyIndices;
	Vector3 direction;
	direction.Subtract(segment->EndPos, segment->StartPos);
	const Vector3 *vertices = Bound->Vertices;
	const phPolygon *polygons = Bound->Polygons;
	intersection->Distance = maxDistance;
	ClearBits(Cell::PolyBits, NumPolys);
	Cell::CurrentBox = 0;
	Cell::BoxMin[0].Set(Min);
	Cell::BoxMax[0].Set(Max);
	Vector3 min(Min);
	Vector3 max(Max);
	Cell *root = Root;
	Vector3 inverse;
	inverse.Set(1.0f / direction.x, 1.0f / direction.y, 1.0f / direction.z);
	NumSegmentTests++;
	for (Cell *cell = FindFirstCell(segment->StartPos, direction, root); cell;
		cell = root->FindNextCell(segment->StartPos, direction, inverse, MinCellSize, min, max)) {
		NumCellTests++;
		int numPolys = cell->GetNumPolys();
		if (numPolys > 0) {
			for (int i = 0; i < numPolys; i++) {
				int index = Cell::PolyIndices[cell->GetFirstPoly() + i];
				if (!TestAndSetBit(Cell::PolyBits, index)) {
					NumPolyTests++;
					if (polygons[index].TestSegmentDirected(vertices, *segment, intersection, intersection->Distance)) {
						NumHits++;
						intersection->Index = index;
						isHit = true;
					}
				} else if (intersection->Index == index && intersection->Distance <= 1.0f) {
					isHit = true;
				}
			}
			if (isHit) {
				Vector3 cellMin(Cell::BoxMin[Cell::CurrentBox]);
				Vector3 cellMax(Cell::BoxMax[Cell::CurrentBox]);
				if (intersection->Position.x >= cellMin.x && intersection->Position.x <= cellMax.x &&
					intersection->Position.y >= cellMin.y && intersection->Position.y <= cellMax.y &&
					intersection->Position.z >= cellMin.z && intersection->Position.z <= cellMax.z)
					return true;
			}
		}
	}
	return isHit;
}

// 10 variants. Only the order of the terms of segment.EndPos.x differs: retail x, z, y, ours z, y, x. 13 more versions with only other
// declarations or names before it all gave the same code.
// Round 11: phSegment::UnTransform (ph/intersection.h) gives the same 8 lines with the references as they are, and 15 or more without them.
// 0x005C0480, 0x005C2CA0
template <class Cell> bool phPolytree<Cell>::TestSegments(phSegmentGroup &group) const
{
	Matrix34 box;
	box.Set3x3(group.Matrix);
	box.d.Set(group.Center);
	box.DotTranspose(*group.BoundMatrix);
	Vector3 center(box.d);
	box.d.Set(group.Matrix.d);
	int numPolys;
	unsigned short *polys;
	FindPolys(center, group.Radius, box, numPolys, polys);
	const phPolygon *polygons = Bound->Polygons;
	const Vector3 *vertices = Bound->Vertices;
	group.NumHits = 0;
	for (int i = 0; i < group.Count; i++) {
		bool isHit = false;
		phSegment segment;
		const Matrix34 &matrix = *group.BoundMatrix;
		const phSegment &worldSegment = *group.Segments[i];
		segment.Flag = worldSegment.Flag;
		matrix.UnTransform(worldSegment.StartPos, segment.StartPos);
		matrix.UnTransform(worldSegment.EndPos, segment.EndPos);
		for (int j = 0; j < numPolys; j++) {
			int index = polys[j];
			if (polygons[index].TestSegmentDirected(vertices, segment, group.Intersections[i], group.Intersections[i]->Distance)) {
				group.Intersections[i]->Index = index;
				isHit = true;
			}
		}
		if (isHit) {
			group.Hits[group.NumHits] = i;
			group.NumHits++;
		}
	}
	return group.NumHits > 0;
}

