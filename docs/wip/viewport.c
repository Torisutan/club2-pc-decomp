// Functions of src/age/gfx/viewport.c that are not exact yet.

// 2 lines differ: retail loads left before it stores the 1.0f of d.w. Locals for the products, a setter that takes 16 floats, other
// orders of the statements and permute.py do not change that. Without the local z the code of Flags differs too.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005FA3F0
void gfxViewport::Ortho(float left, float right, float bottom, float top, float nearClip, float farClip)
{
	float width = 1.0f / (right - left);
	float height = 1.0f / (top - bottom);
	float depth = 1.0f / (farClip - nearClip);
	m_Projection.a.Set(2.0f * width, 0.0f, 0.0f, 0.0f);
	m_Projection.b.Set(0.0f, 2.0f * height, 0.0f, 0.0f);
	m_Projection.c.Set(0.0f, 0.0f, -2.0f * depth, 0.0f);
	float z = -(nearClip + farClip) * depth;
	m_Projection.d.Set(-(left + right) * width, -(bottom + top) * height, z, 1.0f);
	Flags |= FlagProjection;
	Kind |= FlagOrtho;
}

// 14 lines differ, only the order: retail stores each negated float before it loads the next address. Locals for the other floats, a
// setter that takes 16 floats, a constructor, component stores and a second matrix do not change that.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005FA730
void gfxViewport::ComputeCullPlanes(const Matrix44 *view)
{
	if (!view)
		view = &gfxRenderState::GetView();
	Matrix44 planes;
	float leftZ = -Left.y;
	float rightZ = -Right.y;
	planes.a.Set(Left.x, Right.x, 0.0f, 0.0f);
	planes.b.Set(0.0f, 0.0f, 0.0f, 0.0f);
	planes.c.Set(leftZ, rightZ, 1.0f, -1.0f);
	planes.d.Set(0.0f, 0.0f, NearClip, 0.0f);
	CullNear.Dot(planes, *view);
	float topZ = -Top.y;
	float bottomZ = -Bottom.y;
	planes.a.Set(0.0f, 0.0f, 0.0f, 0.0f);
	planes.b.Set(Top.x, Bottom.x, 0.0f, 0.0f);
	planes.c.Set(topZ, bottomZ, -1.0f, 0.0f);
	planes.d.Set(0.0f, 0.0f, -FarClip, 0.0f);
	CullFar.Dot(planes, *view);
}

// 10 lines differ, only the order: retail loads the address of m_Projection before it stores NearClip and FarClip, and pops edi
// before it subtracts nearClip.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005FA8B0
void gfxViewport::Perspective(float fov, float aspect, float nearClip, float farClip)
{
	Fov = fov;
	Aspect = aspect;
	if (aspect == 0.0f)
		aspect = DefaultAspect;
	float half = fov * (PI / 360.0f);
	float tangent = tanf(half);
	TanY = tangent;
	TanX = tangent * aspect;
	float cosine = cosf(half);
	float sine = sinf(half);
	float fovX = 2.0f * atanf(TanX);
	float halfX = fovX * 0.5f;
	float cosineX = cosf(halfX);
	float sineX = sinf(halfX);
	float scaleX = 1.0f / sqrtf(sineX * sineX + cosineX * cosineX);
	Left.Set(-(scaleX * cosineX), -(scaleX * sineX));
	Right.Set(scaleX * cosineX, -(scaleX * sineX));
	float scaleY = 1.0f / sqrtf(sine * sine + cosine * cosine);
	Top.Set(-(scaleY * cosine), -(scaleY * sine));
	Bottom.Set(scaleY * cosine, -(scaleY * sine));

	NearClip = nearClip;
	FarClip = farClip;
	float cotangent = 1.0f / tangent;
	m_Projection.Zero();
	m_Projection.a.x = cotangent / aspect;
	m_Projection.b.y = cotangent;
	float depth = farClip / (farClip - nearClip);
	m_Projection.c.z = -1.0f * depth;
	m_Projection.c.w = -1.0f;
	m_Projection.d.z = -(depth * nearClip);
	Flags |= FlagProjection;
	Kind &= ~FlagOrtho;
	if (gfxPipeline::m_Viewport == this)
		DoFlush();
}
