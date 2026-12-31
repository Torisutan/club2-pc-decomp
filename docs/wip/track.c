// Functions of src/age/fx/track.c that are not exact yet.

// One fxch is missing where direction.z is scaled.
// 0x005787A0
void lvlTrackManager::Update(const Vector3 &position, const Vector3 &normal, lvlTrackType type)
{
	if (type == lvlTrackNone) {
		Starting = false;
		Continued = false;
		Type = lvlTrackNone;
		return;
	}

	if (Type == lvlTrackNone && !Starting) {
		Starting = true;
		Continued = false;
		LastPosition = position;
		SegmentCount = 0;
		return;
	}

	Vector3 direction;
	direction.Subtract(position, LastPosition);
	float distance = sqrtf(direction.x * direction.x + direction.z * direction.z + direction.y * direction.y);
	if (distance < 0.33f)
		return;

	direction.InvScale(distance);
	Vector3 side;
	side.Cross(direction, normal);
	Vector3 left, right;
	left.AddScaled(position, side, -HalfWheelWidth);
	right.AddScaled(position, side, HalfWheelWidth);

	if (Starting) {
		Direction = direction;
		if (!Continued) {
			StartLeft.AddScaled(LastPosition, side, -HalfWheelWidth);
			StartRight.AddScaled(LastPosition, side, HalfWheelWidth);
		}
		AddVertex(type, 0.0f, StartLeft, StartRight);
		Starting = false;
		Type = type;
		AddVertex(type, distance * OneDivWheelWidth, left, right);
		SegmentCount = 2;
		LastPosition = position;
		return;
	}

	float texCoord = distance * OneDivWheelWidth;
	if (!(Direction.Dot(direction) < 0.99f) && !(distance > 2.0f) && Type == type) {
		// Still straight: move the last vertex.
		lvlTrackVertex *vertex = &Vertices[(Head - 1) & Mask];
		vertex->TexCoord = texCoord;
		vertex->Left = left;
		vertex->Right = right;
		return;
	}

	AddVertex(type, texCoord, left, right);
	LastPosition = position;
	if (++SegmentCount >= MaxSegments - 1) {
		Starting = true;
		Continued = true;
		StartLeft = left;
		StartRight = right;
		SegmentCount = 0;
	}
}

// Size is stored after add esp instead of before it.
// 0x00578FE0
lvlTrackManagerList::lvlTrackManagerList(int size)
{
#line 429
	List = NEW lvlTrackManager *[size];
	Size = size;
	Count = 0;
	Instance = this;
	MaxDrawnVertices = 1024;
}
