// Functions of src/mceffects/explosion.cpp that are not exact yet. The classes and static variables are in that file.
#include "../../src/mceffects/explosion.cpp"

// 11 instructions differ, 11 variants. The exe loads 2.0 and multiplies it by t2 where our code adds t2 to itself, and Size is
// stored after the pointer has moved. Not tried: Owner->GetSize() in place of Owner->Size.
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
		Sprites[i].Size = Owner->Size * Radius;
		Sprites[i].Color = ((alpha << 8 | red) << 8 | green) << 8 | blue;
	}
}

// 12 variants. The exe copies the a and b axes of the camera without a call, a through the x87 stack and b with integer moves,
// into 64 bytes of the stack. Ours calls Matrix44::operator=. The rest is the same but for the slots.
// 0x005091A0
void mcExplosionGlow::Draw()
{
	gfxRenderState::SetBlendSet(gfxBlendAdd, 128);
	Matrix34 matrix;
	matrix.Identity3x3();
	matrix.d = Offset;
	matrix.Dot(Owner->Matrix);
	Vector3 right, up, position;
	Matrix44 camera;
	camera = gfxRenderState::GetCamera();
	right = (const Vector3 &)camera.a;
	up = (const Vector3 &)camera.b;
	position = matrix.d;
	right.Scale(Size);
	up.Scale(Size);
	gfxRenderState::SetTexture(Texture);
	gfxRenderState::SetWorld(M34_IDENTITY);
	vglColor((unsigned char)(Alpha * 255.0f) << 24 | 0xffff7f);
	vglBegin(gfxTriangleStrip, 4);
	vglTexCoord2f(0.0f, 0.0f);
	vgl_VERTEX_VCT1(position + right - up);
	vglTexCoord2f(0.0f, 1.0f);
	vgl_VERTEX_VCT1(position + right + up);
	vglTexCoord2f(1.0f, 0.0f);
	vgl_VERTEX_VCT1(position - right - up);
	vglTexCoord2f(1.0f, 1.0f);
	vgl_VERTEX_VCT1(position - right + up);
	vglEnd();
}
