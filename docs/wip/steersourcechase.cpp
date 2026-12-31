// 9 variants: one pair of loads after the call of Errorf (i and isect) is in the other order. Static helper of UpdateRoadPath
// (0x004C3380), which is not written yet.
// The other road at an intersection.
// 0x004C3180
aiRoad *FindBoundingRoad(const aiRoad *isect, const aiRoad *road)
{
	aiRoad *found = 0;
	for (int i = 0; i < isect->NumNeighbors; i++) {
		aiRoad *neighbor = RAILNETWORK->GetRoad(isect->Neighbors[i]);
		if (neighbor != road && neighbor->Type != aiRoad::TYPE_FREEWAY) {
			if (found)
				Errorf("FindBoundingRoad - found >=2 bounding roads (%d %d)", RAILNETWORK->GetIndex(found), RAILNETWORK->GetIndex(neighbor));
			found = neighbor;
		}
	}
	return found;
}
