// For Apply, a guess.
static inline float InvSqrt(float x) { return x != 0.0f ? 1.0f / sqrtf(x) : 0.0f; }

// 10 variants: only one fxch st(1) missing, where the direction is scaled
// 0x00522D40
void mcLight::Apply(int index, const Vector3 &position, float brightness)
{
	gfxLight light;
	light.Type = gfxLight::Directional;
	light.Direction.Subtract(position, Position);
	float distance2 = light.Direction.Mag2();
	light.Direction.Scale(InvSqrt(distance2));
	mcLightType *type = Type;
	float intensity = type->Intensity / distance2;
	float cosine = light.Direction.Dot(Direction);
	float angle = acosf(cosine) * 57.29578f;
	float amount = 0.0f;
	if (angle < 45.0f) {
		float side = (1.0f - angle * (1.0f / 45.0f)) * 2.0f;
		side = Min(side, 1.0f);
		amount = powf(cosine, type->SpotDropoff) * side * intensity;
	}
	light.Diffuse.Scale(type->Color, amount);
	light.Diffuse.Scale(brightness);
	if (light.Diffuse.x > 1.0f)
		light.Diffuse.x = 1.0f;
	if (light.Diffuse.y > 1.0f)
		light.Diffuse.y = 1.0f;
	if (light.Diffuse.z > 1.0f)
		light.Diffuse.z = 1.0f;
	if (Flickers && !On)
		light.Diffuse.Zero();
	gfxRenderState::SetLight(index, &light);
	gfxRenderState::LightEnable(index, true);
}

// 10 variants: retail has another place on the stack for each scaled color, ours shares one, and one fstp is later
// 0x00522F50
void mcLight::Draw(float brightness, bool isNear)
{
	Vector4 glowColor = Type->GlowColor;
	Vector4 flareColor = Type->FlareColor;
	Vector4 color;
	color.Scale(glowColor, brightness);
	Type->GlowColor = color;
	Vector4 color2;
	color2.Scale(flareColor, brightness);
	Type->FlareColor = color2;
	Matrix34 matrix;
	matrix.Identity();
	matrix.d = Position;
	GLOWS->AddCityLight(matrix, Type, isNear);
	Type->GlowColor = glowColor;
	Type->FlareColor = flareColor;
}
