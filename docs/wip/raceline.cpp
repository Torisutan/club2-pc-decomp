// SetCurve 0x004B81E0 waits for this one: it is exact when FollowCircle stands before it.
// About 45 variants, 4 of 82 lines differ: cosf and sinf as arguments of Scale and AddScaled brought it from 22 to 4. Left: in newPosition.y
// retail multiplies toCenter.y first and then direction.y (as in x and z), we the other way round.
// Where the car is after it has driven the distance on a circle.
// Round 11, 15 more (the position first with AddScaled, SubtractScaled, offset as constructor or Set, operators, a named -offset.x, CurveToSegment before it):
// none below 4 lines. SetCurve 0x004B81E0 is exact with any of them, so it only needs a body of FollowCircle above it.
// 0x004B6B80
void FollowCircle(Vector3 &newPosition, Vector3 &newDirection, Vector3 center, float radius, Vector3 position, Vector3 direction,
	float distance)
{
	radius = fabsf(radius);
	float angle = distance / radius;
	Vector3 offset;
	offset.x = (cosf(angle) - 1.0f) * radius;
	offset.z = sinf(angle) * radius;
	Vector3 toCenter;
	toCenter.Subtract(center, position);
	toCenter.Normalize();
	newPosition.Scale(toCenter, -offset.x);
	newPosition.AddScaled(direction, offset.z);
	newPosition.Add(position);
	newDirection.Scale(toCenter, sinf(angle));
	newDirection.AddScaled(direction, cosf(angle));
}

// 10 variants, 4 of 100 lines differ: which value -radius * normal.y loads first.
// Round 9: 1 variant: no change.
// Round 11, 6 variants (Set and AddScaled, Scale and Add, the constructor for normal, a local for -radius): still 4.
// 0x004B70C0
void FUN_004b70c0(Vector2 &position, const Vector2 &place, const Vector2 &way, float radius)
{
	radius = Max(0.0f, radius);
	Vector2 normal;
	normal.x = way.y;
	normal.y = -way.x;
	normal.Normalize();
	Vector2 start;
	start.AddScaled(place, normal, -radius);
	normal.Scale(radius * 2.0f);
	Vector3 start3;
	SetFlat(start3, start);
	Vector3 along;
	SetFlat(along, normal);
	Vector3 point;
	SetFlat(point, position);
	Vector3 closest;
	FindClosestPointSegToPoint(start3, along, point, &closest, &radius);
	position.x = closest.x;
	position.y = closest.z;
}

// 11 variants. Retail adds the terms of each dot product in the order y, z, x and works out 2 lengths before it compares.
// Round 9: Length2()/DotProduct() in places: 69 lines.
// Round 11, 9 variants: 13 lines. The three tests in the order of the source (a.Dot(b) > b.Mag2()) and the radius without a local solved the rest. Left: the
// three products with offset.y are y, z, x in retail and z, y, x in ours, with Dot and with DotProduct, and normal.z goes to memory.
// 0x004B71D0
bool aiRaceLine::FUN_004b71d0()
{
	if (Type == 0) {
		float radius = Place.RightRadius * 0.707107f;
		Vector3 offset;
		offset.Negate(Vector3(Place.Center.x, 0.0f, Place.Center.y));
		offset.Add(Position);
		Vector3 last;
		last.Add(Vector3(Place.Center.x, 0.0f, Place.Center.y), vp);
		if (!(Position.FlatDist2(last) < (LastRadius + 1.0f) * (LastRadius + 1.0f) || offset.Dot(vp) > vp.Mag2() || offset.Dot(vp) > vp.Mag2())) {
			Vector3 normal(up.z, up.y, -up.x);
			float side = offset.Dot(normal);
			if (side > radius)
				Goal.Position.AddScaled(Position, normal, -(side - radius) - 1.5f);
			else if (side < -radius)
				Goal.Position.AddScaled(Position, normal, 1.5f - (side + radius));
			else
				return false;
			Goal.Position.AddScaled(up, -10.0f);
			Goal.Direction.Scale(up, -1.0f);
			Goal.Direction.Scale(0.45f);
			return true;
		}
	}
	return false;
}

// 6 variants. Retail keeps the side in memory and point.x in a register, we do it the other way round.
// Round 10: everything up to the distance in a block of its own, 3 variants: 175 to 186 lines (now 167).
// Round 11, 10 variants: 53 lines. With the two AddScaled the frame, the registers and point.x are right; but retail keeps the side in a local (+0x04) that
// it works out before the comparison and negates in the first branch. Every form with a local for the side gives up point.x (131 to 175 lines).
// 0x004B74E0
bool aiRaceLine::FUN_004b74e0()
{
	Vector3 sum;
	sum.Add(vp, vn);
	Vector3 inside;
	inside.Normalize(sum);
	Vector3 point(up.z, up.y, -up.x);
	Vector3 corner(Place.Center.x, 0.0f, Place.Center.y);
	Vector3 target;
	target.AddScaled(Vector3(Place.Center.x, 0.0f, Place.Center.y), inside, Place.RightRadius);
	if (point.Dot(inside) > 0.0f)
		point.AddScaled(corner, point, -Place.RightRadius * 0.579828f);
	else
		point.AddScaled(corner, point, Place.RightRadius * 0.579828f);
	point.AddScaled(up, 60.0f);
	Vector3 offset;
	offset.Subtract(Position, corner);
	if (offset.Dot(up) > 60.0f) {
		Vector3 toPoint;
		toPoint.Subtract(point, Position);
		Vector3 toTarget;
		toTarget.Subtract(target, Position);
		toPoint.Normalize();
		toTarget.Normalize();
		if (acosf(toPoint.Dot(toTarget)) <= 0.6f) {
			Goal.Position.Set(point);
			Goal.Direction.Set(up);
			Goal.Direction.Negate();
		} else {
			Goal.Position.Set(target);
			Goal.Direction.Set(un);
		}
	} else {
		Goal.Position.Set(target);
		Goal.Direction.Set(un);
	}
	Goal.Direction.Scale(0.45f);
	return true;
}
// 10 variants, 33 of 642 lines differ: which operand of a few sums and products is loaded first, and the sum of the two directions before out.Normalize.
// The center of the circle that touches the ways from the corner to both other places.
// Works out both sides of the road at each place, and which side is the inner one.
// Round 9: Length2()/DotProduct() in places: 42 lines.
// Round 11, 9 variants: 23 lines. Solved: the radii (both branches of ?: with the whole product). pP.Dot(Vector3(...)) or pP.DotProduct for Left puts the
// last product right, but turns other operands. Left: the x product of forward.Dot(inside), and out.Add, where retail loads forward first.
// 0x004B5610
void aiRaceLine::FUN_004b5610()
{
	if (HasLast && HasNext) {
		float radius = Type == 2 ? (1.0f - TurnCos * 0.29289323f) * Place.RightRadius : (1.0f - TurnCos * 0.29289323f) * Place.RightRadius - 0.75f;
		float lastRadius = LastType == 2 ? LastRadius * 0.70710677f : LastRadius * 0.70710677f - 0.75f;
		float nextRadius;
		if (NextType == 2) {
			if (HasThird)
				nextRadius = (1.0f - ThirdCos * 0.29289323f) * NextRadius;
			else
				nextRadius = NextRadius * 0.70710677f;
		} else {
			if (HasThird)
				nextRadius = (1.0f - ThirdCos * 0.29289323f) * NextRadius;
			else
				nextRadius = NextRadius * 0.70710677f;
			nextRadius -= 0.75f;
		}
		radius = Max(1.0f, radius);
		lastRadius = Max(1.0f, lastRadius);
		nextRadius = Max(1.0f, nextRadius);

		pP.Set(-up.z, 0.0f, up.x);
		if (pP.Dot(un) < 0.0f)
			pP.Negate();
		pN.Set(-un.z, 0.0f, un.x);
		float cosine = up.Dot(pN);
		if (cosine < -0.01f || (cosine < 0.01f && pP.Dot(pN) < 0.0f))
			pN.Negate();
		pC.Add(pP, pN);
		pC.Normalize();
		if (HasThird) {
			ThirdSameTurn = ut.Dot(pN) >= 0.0f ? true : false;
			pT.Set(-ut.z, 0.0f, ut.x);
			if (un.Dot(pT) >= 0.0f)
				pT.Negate();
			if (!ThirdSameTurn)
				pT.Negate();
			pNTurn.Set(pN);
			pNTurn.Add(pT);
			pNTurn.Normalize();
		} else {
			pNTurn.Set(pN);
		}
		if (pC.Dot(pN) <= 0.0f || pP.Dot(pC) <= 0.0f)
			Errorf("m_pC doesn't point to the insde of the turn!?!");
		if (pN.Dot(pNTurn) < -0.01f)
			Errorf("m_pNTurn doesn't point to the inside of the current turn");

		Vector3 corner;
		SetFlat(corner, Place.Center);
		Vector2 inside;
		SetFlat(inside, pC);
		float along = fabsf(inside.Dot(Place.Direction));
		float scale = 1.0f / Place.RightRadius;
		Vector2 forward;
		forward.Scale(Place.Direction, sqrtf(Place.LeftRadius * scale) * along + 0.001f);
		if (forward.Dot(inside) < 0.0f) {
			forward.x = -forward.x;
			forward.y = -forward.y;
		}
		Vector2 across;
		across.Scale(Place.Direction, 1.0f - along * along + 0.001f);
		across.Set(-across.y, across.x);
		if (inside.Dot(across) < 0.0f) {
			across.x = -across.x;
			across.y = -across.y;
		}
		Vector2 out;
		out.Add(across, forward);
		out.Normalize();
		along = fabsf(out.Dot(Place.Direction));
		float width = ((1.0f - along) * Place.RightRadius + along * Place.LeftRadius) * scale * radius;
		SetFlat(Ci, out);
		Ci.Scale(width);
		Ci.Add(corner);
		SetFlat(Co, out);
		Co.Scale(-width);
		Co.Add(corner);
		Ni.Add(corner, vn);
		Ni.AddScaled(pNTurn, nextRadius);
		No.Add(corner, vn);
		No.AddScaled(pNTurn, -nextRadius);
		Pi.Add(corner, vp);
		Pi.AddScaled(pP, lastRadius);
		Po.Add(corner, vp);
		Po.AddScaled(pP, -lastRadius);
		PoFar.Lerp(2.0f, Co, Po);
		PiFar.Lerp(2.0f, Ci, Pi);
		NoFar.Lerp(2.0f, Co, No);
		NiFar.Lerp(2.0f, Ci, Ni);
		Left = Vector3(up.z, 0.0f, -up.x).DotProduct(pP) > 0.0f;
		if (HasThird) {
			Ti.Add(corner, vn);
			Ti.Add(vt);
			Ti.AddScaled(pT, ThirdRadius);
			To.Add(corner, vn);
			To.Add(vt);
			To.AddScaled(pT, -ThirdRadius);
		}
	} else {
		Valid = false;
	}
}

// Round 9, 13 more: Max and a local for the clamped turn leave 89 to 91 lines. Retail calls the last Clamp (0x004503C0) where ours expands it,
// so the original had more inline calls before it. That changes the whole end of the function.
// 8 variants, 102 of 416 lines differ: the stack places of five floats, and the flag for the side is only in memory in retail, ours keeps it in dl.
// Round 11, 10 variants: 46 lines. The last Clamp is a call when it stands in an inline function of its own (ours: HoldRadius), and SetFlat for the corner
// solved the distance to the last place. Left: the order of the two ?: for the turn, the places of four floats, and found, which retail writes to memory.

// Keeps a radius above the one of a curvature. Our guess of an inline function.
inline float HoldRadius(float radius, float limit)
{
	return 1.0f / Clamp(1.0f / radius, -limit, limit);
}

// 0x004B7C10
void aiRaceLine::Drifts(bool &innerFound, float &innerRadius, bool &outerFound, float &outerRadius)
{
	innerFound = false;
	outerFound = false;
	innerRadius = 0.0f;
	outerRadius = 0.0f;
	float forward = -up.Dot(Direction);
	float turn = 1.0f - forward * forward;
	turn *= Direction.Dot(pP) < 0.0f ? (Left ? 1.0f : -1.0f) : (!Left ? 1.0f : -1.0f);
	if (forward <= 0.7f)
		return;
	Vector3 outerLast;
	outerLast.Lerp(0.1f, PoFar, PiFar);
	Vector3 innerLast;
	innerLast.Lerp(0.1f, PiFar, PoFar);
	Vector3 outer;
	outer.Lerp(0.1f, Co, Ci);
	Vector3 inner;
	inner.Lerp(0.1f, Ci, Co);
	Vector3 center;
	float radius = 0.0f;
	bool outerHit = CurveToSegment(center, radius, outerLast, outer, Position, Direction, !Left, true);
	bool innerHit = CurveToSegment(center, radius, innerLast, inner, Position, Direction, Left, true);
	if (outerHit && innerHit)
		Errorf("aiRaceLine:Drifts - drift inside and out");
	bool hit = outerHit || innerHit;
	if (hit) {
		if (outerHit && fabsf(1.0f / radius) > MaxCurvature)
			radius = Sign(radius) / MaxCurvature;
		else if (innerHit && fabsf(1.0f / radius) > MaxCurvature)
			radius = Sign(radius) / MaxCurvature;
	}

	bool atSide = false;
	float sideRadius = 0.0f;
	Vector3 offset;
	offset.Subtract(Co, PoFar);
	float outerDistance = DistanceLineToPoint(PoFar, offset, Position);
	offset.Subtract(Ci, PiFar);
	float innerDistance = DistanceLineToPoint(PiFar, offset, Position);
	Vector3 corner;
	SetFlat(corner, Place.Center);
	offset.Add(corner, vp);
	if (Position.Dist2(offset) > LastRadius * LastRadius) {
		float share = outerDistance / (innerDistance + outerDistance);
		float edge = share > 0.5f ? 1.0f - share : share;
		float amount = Max(1.0f - edge * 3.0f, 0.0f);
		if (amount > 0.1f) {
			atSide = true;
			sideRadius = (Left ? 1.0f : -1.0f) * (share < 0.5f ? 1.0f : -1.0f) / (amount * MaxCurvature);
		}
	}

	bool turns = false;
	float turnRadius = 0.0f;
	float side = Clamp(turn * 10.0f, -1.0f, 1.0f);
	if (fabsf(side) > 0.01f) {
		turns = true;
		turnRadius = 1.0f / (side * MaxCurvature);
	}
	bool found = turns | atSide | hit;
	if (found) {
		float turnCurvature = turns ? 1.0f / turnRadius : 0.0f;
		float sideCurvature = atSide ? 0.5f / sideRadius : 0.0f;
		float hitCurvature = hit ? 1.25f / radius : 0.0f;
		radius = 1.0f / (hitCurvature + sideCurvature + turnCurvature);
		radius = HoldRadius(radius, MaxCurvature);
		if (radius > 0.0f) {
			if (!Left) {
				outerFound = true;
				outerRadius = radius;
			} else {
				innerFound = true;
				innerRadius = radius;
			}
		} else if (radius < 0.0f) {
			if (Left) {
				outerFound = true;
				outerRadius = radius;
			} else {
				innerFound = true;
				innerRadius = radius;
			}
		}
	}
}

// EXACT once FollowCircle 0x004B6B80 stands before it.
// 0x004B81E0
bool aiRaceLine::SetCurve(float radius, bool limit)
{
	float curve;
	if (limit)
		curve = LimitRadius(radius);
	else
		curve = radius;
	Vector3 position;
	Vector3 direction;
	GetCenter(position, curve);
	FollowCircle(position, direction, position, curve, Position, Direction, Min(18.0f, fabsf(curve * PI)));
	Goal.Position.Set(position);
	Goal.Direction.Set(direction);
	CurveRadius = curve;
	return true;
}

// 10 variants. Only the stack places of the eight distances differ, and which operand of the first dot product is loaded first for x.
// Round 11, 9 variants (the operands of the dot product in every form, the distances declared elsewhere, ?: for the first choice): none better.
// up.Dot(Direction) is right for z and y, Direction.Dot(up) for x. leftInner and leftInner2 stand before left in retail's frame, after rightInner in ours.
// 0x004B8B30
bool aiRaceLine::FUN_004b8b30()
{
	if (up.Dot(Direction) > 0.0f) {
		Vector2 position;
		SetFlat(position, Position);
		Vector2 side(-Direction.z, Direction.x);
		side.Normalize();
		Vector2 right;
		right.AddScaled(position, side, MinTurnRadius);
		Vector2 left;
		left.AddScaled(position, side, -MinTurnRadius);

		Vector2 start;
		SetFlat(start, Pi);
		Vector2 end;
		SetFlat(end, Ci);
		Vector2 way;
		way.Subtract(end, start);
		Vector2 normal(-way.y, way.x);
		normal.Normalize();
		if (normal.x * pP.x + normal.y * pP.z > 0.0f) {
			normal.x = -normal.x;
			normal.y = -normal.y;
		}
		float radius = MinTurnRadius * 1.4f;
		float leftInner, leftInner2, rightInner, rightInner2;
		GetCircleDistances(left, radius, start, normal, leftInner, leftInner2);
		GetCircleDistances(right, radius, start, normal, rightInner, rightInner2);

		SetFlat(start, Po);
		SetFlat(end, Co);
		way.Subtract(end, start);
		normal.Set(-way.y, way.x);
		normal.Normalize();
		if (normal.x * pP.x + normal.y * pP.z < 0.0f) {
			normal.x = -normal.x;
			normal.y = -normal.y;
		}
		float leftOuter, leftOuter2, rightOuter, rightOuter2;
		GetCircleDistances(left, radius, start, normal, leftOuter, leftOuter2);
		GetCircleDistances(right, radius, start, normal, rightOuter, rightOuter2);

		bool back = side.x * up.x + side.y * up.z < 0.0f;
		bool inside = pP.x * Direction.x + pP.z * Direction.z > 0.0f;
		float leftRoom, rightRoom;
		if (back) {
			if (inside)
				rightRoom = Min(rightInner, rightInner2);
			else
				rightRoom = Min(rightOuter, rightOuter2);
			leftRoom = Min(leftInner, leftInner2, leftOuter, leftOuter2);
		} else if (inside) {
			rightRoom = Min(rightInner, rightInner2, rightOuter, rightOuter2);
			leftRoom = Min(leftInner, leftInner2);
		} else {
			rightRoom = Min(rightInner, rightInner2, rightOuter, rightOuter2);
			leftRoom = Min(leftOuter, leftOuter2);
		}
		radius = MinTurnRadius * (4.0f / 7.0f);
		if (leftRoom > rightRoom)
			SetCurve(-radius, false);
		else
			SetCurve(radius, false);
		return true;
	}
	return false;
}

// About 25 variants, 4 of 248 lines differ: in the product of Direction and pP retail loads Direction.x first, but pP.y and pP.z.
// Round 9: DotProduct for both products and the points before the ways brought it from 12 to 4.
// Round 11, 10 variants (the product in a local, both factors and both functions turned, the sign first, along before across): still 4.
// 0x004B8F50
void aiRaceLine::OutOfCorridor200(float &radius, Vector3 &center, bool &inside, bool &outside)
{
	inside = false;
	outside = false;
	Vector3 inner;
	inner.Set(Ci);
	Vector3 innerWay;
	innerWay.Subtract(PiFar, Ci);
	Vector3 outer;
	outer.Set(Co);
	Vector3 outerWay;
	outerWay.Subtract(PoFar, Co);
	float outerDistance = DistanceLineToPoint(outer, outerWay, Position);
	float innerDistance = DistanceLineToPoint(inner, innerWay, Position);
	bool innerOut = IsOutside(PiFar, Ci, Position);
	bool outerOut = IsOutside(PoFar, Co, Position);
	if (innerOut || outerOut) {
		int side = Left ? 1 : -1;
		float free;
		Vector3 tangent;
		if (FindFreeRadius(free, side * (innerDistance < outerDistance ? 1 : -1) == 1))
			DrawCircle(free, tangent);
	}
	if (!innerOut && !outerOut) {
		if (outerDistance < 0.65f) {
			outerOut = true;
			outerDistance = (0.65f - outerDistance) * 0.5f;
		} else if (innerDistance < 0.65f) {
			innerOut = true;
			innerDistance = (0.65f - innerDistance) * 0.5f;
		} else {
			return;
		}
	}
	if (innerOut && outerOut)
		Errorf("aiRaceLine:OutOfCorridor200 - inside and outside?");
	float distance;
	if (innerOut) {
		distance = innerDistance;
		inside = true;
	}
	if (outerOut) {
		distance = outerDistance;
		outside = true;
	}
	float side = (Left ? 1.0f : -1.0f) * (innerOut ? -1.0f : 1.0f);
	if (!innerOut && !outerOut)
		return;
	float across = Direction.DotProduct(pP) * (outerOut ? 1.0f : -1.0f);
	float along = -Direction.DotProduct(up);
	float curve = GetReturnRadius(distance, across);
	if (across > 0.17f) {
		inside = false;
		outside = false;
	} else if (along > 0.0f) {
		curve *= side;
	} else {
		curve = across < -0.70710677f ? curve * side : -(curve * side);
	}
	radius = curve;
	GetCenter(center, curve);
}

// More than 40 variants. All instructions are the same; only the jump at 0x004B997D (FUN_004b88b0 is true) goes to the "return true" of the
// same branch in retail, and to the one at the end of the function in ours.
// 0x004B98C0
bool aiRaceLine::ChooseCurve()
{
	if (OuterFound && ExitFound && CornerFound) {
		if (FUN_004b9550())
			return true;
	} else if (ExitFound && CornerFound) {
		if (FUN_004b88f0())
			return true;
	} else if (OuterFound && CornerFound) {
		if (FUN_004b8ab0())
			return true;
	} else if (InnerFound && CornerFound) {
		if (FUN_004b8ad0())
			return true;
	} else if (OuterFound && ExitFound) {
		if (FUN_004b8a60())
			return true;
	} else if (CornerFound) {
		if (!FUN_004b88b0())
			SetCurve(10000.0f, true);
		return true;
	} else {
		if (ExitFound)
			return false;
		if (FUN_004b8b30())
			return true;
		if (OuterFound) {
			SetCurve(OuterRadius, true);
			return true;
		}
		if (!InnerFound)
			return false;
		SetCurve(InnerRadius, true);
		return true;
	}
	return false;
}

static bool DrawOuter;                                   // 0x00699075
static bool DrawInner;                                   // 0x00699076
static bool DrawCorner;                                  // 0x00699077
static bool DrawExit;                                    // 0x00699078
static bool DrawOuterDrift;                              // 0x00699079
static bool DrawInnerDrift;                              // 0x0069907A
static bool DrawThird;                                   // 0x0069907B
static bool UseThird = true;                             // 0x0066296C

// 9 variants, 87 of 551 lines differ: stack places of the bools, and how the bool of the two IsLeftOfLine tests is inverted.
// Round 11, 10 variants: 31 lines, 7 without the numbers. `Left ? IsLeftOfLine(..) : !IsLeftOfLine(..)` solved the first test (93 to 34), the Clamp inside
// the Lerp the end of the exit curve. Left: nextRadius is written and read in another order, radius and the temporary have changed places,
// and ours joins the two `ExitRadius = radius`, retail does not.
// 0x004B99E0
bool aiRaceLine::FUN_004b99e0()
{
	UpdateUnknown3C();
	OuterRadius = 0.0f;
	InnerRadius = 0.0f;
	CornerRadius = 0.0f;
	ExitRadius = 0.0f;
	IdealRadius = 0.0f;
	Vector3 center;
	Vector3 tangent;
	Vector3 curveCenter;
	bool ideal = IdealTurn(center, IdealRadius, tangent, Co, Ci, Po, No);
	IdealDistance = GetTurnDistance(Position, Direction, Po, Co, Ci, center, IdealRadius, tangent);
	if (ideal) {
		if (HasThird && !ThirdSameTurn && fabsf(ThirdCos) < 0.7f) {
			float nextRadius;
			IdealTurn(tangent, nextRadius, curveCenter, Ni, No, Ci, Ti);
			float height = Height + 2.0f;
			tangent.y = height;
			float distance = tangent.Dist(center);
			float turnRadius = fabsf(IdealRadius);
			nextRadius = fabsf(nextRadius);
			if (nextRadius + turnRadius > distance) {
				if (turnRadius > nextRadius)
					turnRadius = Max(distance - nextRadius - 1.0f, nextRadius);
				if (nextRadius + turnRadius > distance) {
					float t = (distance - turnRadius - nextRadius) / (turnRadius * -0.66f - nextRadius * 0.34f);
					turnRadius *= 1.0f - 0.66f * t;
					nextRadius *= 1.0f - t * 0.34f;
				}
				turnRadius = Min(turnRadius, nextRadius * 1.5f);
				GetTurnCenter(center, turnRadius, Po, Co, No);
				center.y = height;
				Ci.AddScaled(center, pC, -turnRadius);
				IdealRadius = Sign(IdealRadius) * turnRadius;
			}
		}
		Goal.Unknown20 = fabsf(IdealRadius * 0.5f);
		Goal.Unknown1C = Position.Dist(Ci);
	}

	bool innerFound, outerFound;
	FindCorridor(innerFound, InnerRadius, center, outerFound, OuterRadius, curveCenter);
	if (outerFound && DrawOuter)
		DrawCircle(OuterRadius, curveCenter);
	if (innerFound && DrawInner)
		DrawCircle(InnerRadius, curveCenter);
	Drifts(InnerDrifts, InnerDriftRadius, OuterDrifts, OuterDriftRadius);
	if (InnerDrifts && DrawInnerDrift)
		DrawCircle(InnerDriftRadius, curveCenter);
	if (OuterDrifts && DrawOuterDrift)
		DrawCircle(OuterDriftRadius, curveCenter);

	bool inside = Left ? IsLeftOfLine(Co, No, Position) : !IsLeftOfLine(Co, No, Position);
	if (inside) {
		tangent.Subtract(Co, No);
		tangent.Scale(2.0f);
		tangent.Add(Co);
		ExitFound = CurveToSegment(curveCenter, ExitRadius, tangent, No, Position, Direction, !Left, true);
	} else {
		ExitFound = false;
		ExitRadius = 0.0f;
	}
	if (HasThird) {
		float radius;
		inside = IsLeftOfLine(No, To, Position) ? Left : !Left;
		if (inside) {
			tangent.Subtract(To, No);
			tangent.Scale(2.0f);
			tangent.Add(To);
			bool found = CurveToSegment(curveCenter, radius, No, tangent, Position, Direction, !Left, false);
			if (DrawThird && found)
				DrawCircle(radius, curveCenter);
			if (found && (!ExitFound || fabsf(radius) < fabsf(ExitRadius))) {
				if (!ExitFound) {
					ExitRadius = radius;
					ExitFound = true;
				} else {
					float exit = 1.0f / ExitRadius;
					ExitRadius = 1.0f / Lerp(Clamp((150.0f - Co.Dist(No)) * 0.01f, 0.0f, 1.0f), exit, 1.0f / radius);
					ExitFound = true;
				}
			}
		} else if (UseThird && !ThirdSameTurn && fabsf(ThirdCos) < 0.7f) {
			center.Set(Ni);
			tangent.Subtract(Co, center);
			tangent.Scale(2.0f);
			tangent.Add(Co);
			if (CurveToSegment(curveCenter, radius, tangent, center, Position, Direction, !Left, true)) {
				DrawCircle(radius, curveCenter);
				ExitRadius = radius;
			}
		}
	}
	if (DrawExit && ExitFound)
		DrawCircle(ExitRadius, curveCenter);
	bool cornerFound = CurveToPoint(curveCenter, CornerRadius, Ci, Position, Direction);
	if (cornerFound && DrawCorner)
		DrawCircle(CornerRadius, curveCenter);
	OuterFound = outerFound;
	InnerFound = innerFound;
	CornerFound = cornerFound;
	if (!ChooseCurve())
		FUN_004b73f0();
	return true;
}
