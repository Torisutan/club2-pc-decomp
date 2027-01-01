// Functions of src/mceffects/carreflection.cpp that are not exact yet.
#include "../../src/mceffects/carreflection.cpp"

#include "mcgame/car.h"
#include "mcgame/carmodel.h"
#include "mcgame/player.h"
#include "mcgame/playermgr.h"
#include "mceffects/mcspotlight.h"
#include "vector/matrix34.h"

// 10 variants. The exe tests the flag before it subtracts nearClip, ours after it. With a static flag the test is right, but then the
// load of farClip stands earlier.
// Makes the matrix for a perspective, fov is in degrees.
// Another 8: the best has 2 lines.
// 0x00511D80
void MakeProjection(float fov, float aspect, float nearClip, float farClip, Matrix44 &matrix)
{
	float scale = 1.0f / tanf(fov * (3.14159265f / 180.0f) * 0.5f);
	matrix.Zero();
	matrix.a.x = scale / aspect;
	matrix.b.y = scale;
	float range = farClip - nearClip;
	if (HeadlightProjectionD3D) {
		float depth = farClip / range;
		matrix.c.z = ProjectionSign * depth;
		matrix.c.w = ProjectionSign;
		matrix.d.z = -(depth * nearClip);
	} else {
		float depth = 1.0f / range;
		matrix.c.z = (nearClip + farClip) * ProjectionSign * depth;
		matrix.c.w = ProjectionSign;
		matrix.d.z = depth * nearClip * farClip * -2.0f;
	}
}

// 10 variants. The exe loads nearClip and farClip once in the last else block and keeps height on the stack, ours loads them again
// from the globals. The rest is only other registers.
// 0x00511E20
void mcCarReflection::FUN_00511e20()
{
	Matrix44 camera;
	memcpy(&camera, &gfxRenderState::GetCamera(), sizeof(camera));
	Matrix34 car;
	car.Identity();
	car.Set(GetPlayer(PLAYERMGR->GetCurrent())->Car->Matrix);
	Matrix34 aim;
	GetPlayer(PLAYERMGR->GetCurrent())->Car->GetModel()->GetHeadlight(0)->GetAim(aim);
	Matrix34 light;
	light.Dot(aim, car);
	Matrix44 inverse;
	inverse.FromMatrix34(light);
	inverse.Inverse();

	Matrix44 bias;
	bias.a.Set(0.5f, 0.0f, 0.0f, 0.0f);
	bias.b.Set(0.0f, 0.5f, 0.0f, 0.0f);
	bias.c.Set(0.0f, 0.0f, 0.5f, 0.0f);
	bias.d.Set(0.5f, 0.5f, 0.5f, 1.0f);
	Matrix44 half;
	half.Identity();
	half.a.x = 0.5f;
	half.b.y = 0.5f;

	Matrix44 projection;
	if (UseMakeProjection) {
		MakeProjection(HeadlightFov * 57.2957795f, HeadlightAspect, HeadlightNear, HeadlightFar, projection);
	} else {
		float nearClip = HeadlightNear;
		float farClip = HeadlightFar;
		float angle = HeadlightFov * 0.5f;
		float height = cosf(angle) / sinf(angle);
		float width = height / HeadlightAspect;
		projection.a.Set(nearClip / width * 2.0f, 0.0f, 0.0f, 0.0f);
		projection.b.Set(0.0f, nearClip / height * 2.0f, 0.0f, 0.0f);
		float depth = nearClip - farClip;
		projection.c.Set(0.0f, 0.0f, farClip / depth, -1.0f);
		projection.d.Set(0.0f, 0.0f, farClip * nearClip / depth, 0.0f);
	}

	Matrix44 matrix;
	matrix.Identity();
	matrix.Dot(camera);
	matrix.Dot(inverse);
	matrix.Dot(projection);
	matrix.Dot(bias);
	memcpy(&ViewTexMatrix, &matrix, sizeof(matrix));

	Matrix34 mask;
	mask.Set(light);
	mask.Rotate(mask.b, -1.57079633f);
	float size = 50.0f;
	if (GetPlayer(PLAYERMGR->GetCurrent())->Car->GetModel()->GetHeadlight(0)->HighBeam)
		size = 100.0f;
	mask.Scale(size, size, size);
	Vector3 offset;
	offset.Scale(mask.a, -0.03f);
	mask.d.Add(offset);
	inverse.FromMatrix34(mask);
	inverse.Inverse();
	bias.a.Set(0.5f, 0.0f, 0.0f, 0.0f);
	bias.b.Set(0.0f, 0.5f, 0.0f, 0.0f);
	bias.c.Set(0.0f, 0.0f, 0.5f, 0.0f);
	bias.d.Set(0.5f, 0.5f, 0.5f, 1.0f);
	MakeProjection(HeadlightFov * 57.2957795f, HeadlightAspect, HeadlightNear, HeadlightFar, projection);
	matrix.Identity();
	matrix.Dot(camera);
	matrix.Dot(inverse);
	matrix.Dot(bias);
	memcpy(&HeadlightTexMatrix, &matrix, sizeof(matrix));
}
