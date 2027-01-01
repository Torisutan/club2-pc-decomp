// Functions of src/mceffects/explosion.cpp that are not exact yet. The classes and static variables are in that file.
#include "../../src/mceffects/explosion.cpp"

// 7 lines, 20 variants. The exe loads 2.0 and multiplies it by t2 where our code adds t2 to itself (the other two products with 2.0 are
// additions in the exe too); three instructions in front of the loop are alignment that follows from it. Also tried: -2.0f, 2.0, t2 + t2.
// Round 11, 6 more (an inline for the curve, its end as a local, each part named, 2 as int): no change.
// 0x00508A30
void mcExplosionParticles::Update()
{
	float t = Owner->GetAge();
	if (t <= 1.0f) {
		float t2 = t * t;
		float t3 = t2 * t;
		Radius = (t3 - 2.0f * t2 + t) * StartRate + (t2 * 3.0f - t3 * 2.0f) * 2.0f + (t3 - t2) * EndRate;
	} else {
		Radius = (t - 1.0f) * EndRate + 2.0f;
	}
	Radius *= 5.0f;

	Vector3 position = ORIGIN;
	for (int i = 0; i < Count; i++) {
		float heat = 1.0f - (Owner->Time * 2.0f + LifeOffsets[i]) / Owner->Life + (position.y + 1.0f) * 0.5f;
		if (heat > 1.0f)
			heat = 1.0f;
		else if (heat < 0.0f)
			heat = 0.0f;
		int index = (int)(heat * 255.0f) * 4;
		unsigned char red = Palette[index];
		unsigned char green = Palette[index + 1];
		unsigned char blue = Palette[index + 2];
		unsigned char alpha;
		if (Owner->GetAge() < 1.0f) {
			alpha = 127;
		} else {
			float fade = Owner->GetAge() - 1.0f;
			if (fade > 1.0f)
				fade = 1.0f;
			alpha = (unsigned char)((1.0f - fade) * 127.0f);
		}

		position = Positions[i];
		position.z = 0.0f;
		position.RotateZ(Owner->Time * -0.75f);
		position.x += 1.0f;
		position.RotateY(Positions[i].z);
		Sprites[i].Position = position;
		Sprites[i].Size = Owner->GetSize() * Radius;
		Sprites[i].Color = ((alpha << 8 | red) << 8 | green) << 8 | blue;
	}
}
