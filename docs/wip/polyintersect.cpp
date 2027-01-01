// Not exact yet, from src/age/ph/polyintersect.cpp.

// 10 variants. Only two registers are swapped: retail has Results in ecx and result in edx. The variables are in src/age/ph/polyintersect.cpp.
// Round 8 (10 variants): pointer in place of the reference, a reference to Results[0], other operand orders: the same two registers.
// Round 9 (two batches): Results[NumResults] written out (40), nested ifs (34), the count in a local, inline tests, a pointer to the first result: never below these 22.
// 0x005D2E30
void AddVertex(bool ofB)
{
	if (NumResults == 0) {
		NumLeftA = NumA;
		NumLeftB = NumB;
	}
	phPolyIntersection &result = Results[NumResults];
	if (!ofB) {
		if (NumResults > 0 && Results[0].Type == phPolyIntersection::VERTEXA && Results[0].IndexA == IndexA) {
			OverlapState = 4;
			return;
		}
		result.Type = phPolyIntersection::VERTEXA;
		result.IndexA = IndexA;
		NumResults++;
	} else {
		if (NumResults > 0 && Results[0].Type == phPolyIntersection::VERTEXB && Results[0].IndexB == IndexB) {
			OverlapState = 4;
			return;
		}
		result.Type = phPolyIntersection::VERTEXB;
		result.IndexB = IndexB;
		NumResults++;
	}
}

// EXACT as soon as AddVertex is in the same file (checked): the compiler then knows which registers it keeps. Move all three back together.
// 0x005D2EE0
void AddAllVertices(bool ofB)
{
	if (!ofB) {
		for (IndexA = 0; IndexA < NumA; IndexA++)
			AddVertex(false);
	} else {
		for (IndexB = 0; IndexB < NumB; IndexB++)
			AddVertex(true);
	}
}

// EXACT as soon as AddVertex is in the same file (checked): the compiler then knows which registers it keeps. Move all three back together.
// 0x005D2F70
int phIntersectPolygons(int numA, const Vector2 *pointsA, int numB, const Vector2 *pointsB, phPolyIntersection *results)
{
	PointsA = pointsA;
	PointsB = pointsB;
	NumA = numA;
	NumLeftA = numA;
	NumB = numB;
	NumLeftB = numB;
	Results = results;
	ComputeEdges(numA, pointsA, EdgesA, OffsetsA);
	ComputeEdges(numB, pointsB, EdgesB, OffsetsB);
	MovesA = false;
	NumSteps = (numB + numA) * 2;
	NumResults = 0;
	IndexA = 0;
	IndexB = 0;
	OtherNextDistance = ComputeDistance(pointsA[1], EdgesB[0], OffsetsB[0]);
	NextDistance = ComputeDistance(pointsB[1], EdgesA[0], OffsetsA[0]);
	OtherDistance = ComputeDistance(pointsA[0], EdgesB[0], OffsetsB[0]);
	Distance = ComputeDistance(pointsB[0], EdgesA[0], OffsetsA[0]);
	if (NextDistance >= 0.0f) {
		if (OtherNextDistance < 0.0f) {
			if (OtherDistance > 0.0f && Distance < 0.0f) {
				if (NextDistance == 0.0f) {
					OverlapState = 3;
				} else {
					OverlapState = 2;
					AddCrossing();
				}
			} else {
				OverlapState = 0;
			}
		} else {
			if (NextDistance < Distance) {
				OverlapState = 0;
			} else if (OtherNextDistance < OtherDistance) {
				OverlapState = 0;
				SwapPolygons();
			} else {
				OverlapState = 0;
			}
		}
	} else if (OtherNextDistance >= 0.0f) {
		if (OtherDistance < 0.0f && Distance > 0.0f) {
			if (OtherNextDistance == 0.0f) {
				OverlapState = 3;
			} else {
				OverlapState = 2;
				AddCrossing();
			}
		} else {
			OverlapState = 0;
		}
		NextDistance = OtherNextDistance;
		Distance = OtherDistance;
		MovesA = true;
	} else {
		OverlapState = 1;
		if (OtherDistance < OtherNextDistance) {
			NextDistance = OtherNextDistance;
			Distance = OtherDistance;
			MovesA = true;
		}
	}
	for (;;) {
		switch (OverlapState) {
		case 0:
		{
			bool isNearing = NextDistance < Distance;
			for (;;) {
				if (--NumSteps <= 0) {
					AddAllVertices(MovesA);
					OverlapState = 4;
					break;
				}
				Advance();
				Distance = NextDistance;
				UpdateNextDistance();
				if (NextDistance < 0.0f) {
					UpdateOtherDistance();
					UpdateOtherNextDistance();
					if (OtherDistance >= 0.0f) {
						isNearing = false;
						SwapPolygons();
					} else {
						if (OtherNextDistance <= 0.0f) {
							if (OtherNextDistance == 0.0f)
								OverlapState = 3;
							else
								OverlapState = 1;
						} else {
							OverlapState = 2;
							if (Distance > 0.0f)
								AddCrossing();
							else
								AddMovingVertex();
						}
						SwapPolygons();
						break;
					}
				} else if (isNearing) {
					if (NextDistance >= Distance) {
						OverlapState = 4;
						if (NextDistance == Distance)
							SetSingleResult(-1);
						else
							SetSingleResult(MovesA ? -2 : -3);
						break;
					}
				} else {
					isNearing = NextDistance < Distance;
				}
			}
			break;
		}
		case 1:
			for (;;) {
				if (--NumSteps <= 0) {
					AddAllVertices(!MovesA);
					OverlapState = 4;
					break;
				}
				Advance();
				Distance = NextDistance;
				UpdateOtherNextDistance();
				if (OtherNextDistance >= 0.0f) {
					UpdateOtherDistance();
					OverlapState = 0;
					SwapPolygons();
					break;
				}
				UpdateNextDistance();
				if (NextDistance < 0.0f)
					continue;
				UpdateOtherDistance();
				if (OtherDistance > 0.0f) {
					if (NextDistance == 0.0f) {
						OverlapState = 3;
					} else {
						OverlapState = 2;
						AddCrossing();
					}
					break;
				}
				if (OtherDistance == 0.0f) {
					if (NextDistance > 0.0f) {
						OverlapState = 2;
						AddOtherVertex();
						break;
					}
				} else {
					OverlapState = 0;
					break;
				}
			}
			break;
		case 2:
			Advance();
			while (OverlapState != 4) {
				Distance = NextDistance;
				UpdateNextDistance();
				if (NextDistance < 0.0f) {
					UpdateOtherNextDistance();
					if (OtherNextDistance > 0.0f) {
						if (Distance > 0.0f) {
							UpdateOtherDistance();
							AddCrossing();
						} else {
							AddMovingVertex();
						}
					} else {
						OverlapState = 3;
					}
					SwapPolygons();
					break;
				}
				Advance();
			}
			break;
		case 3:
			Advance();
			while (OverlapState != 4) {
				Distance = NextDistance;
				UpdateOtherNextDistance();
				AddMovingVertex();
				if (OverlapState == 4)
					break;
				if (OtherNextDistance >= 0.0f) {
					OverlapState = 2;
					SwapPolygons();
					break;
				}
				UpdateNextDistance();
				if (NextDistance > 0.0f) {
					OverlapState = 2;
					if (Distance < 0.0f) {
						UpdateOtherDistance();
						AddCrossing();
					}
					break;
				}
				Advance();
			}
			break;
		case 4:
			return NumResults;
		}
	}
}

// EXACT, but inline and only used by phIntersectPolygons, so it moves with it.
// 0x005D2AF0
inline void SwapPolygons()
{
	MovesA = !MovesA;
	NextDistance = OtherNextDistance;
	Distance = OtherDistance;
}
