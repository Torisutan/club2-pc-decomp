// Functions of src/age/cam/appcs.c that are not exact yet.

// Only the last copy (b and c of Camera go through pointers) and the load order of AppYPos * seconds differ. It is exact with an inline copy that uses Set for a and = for b and c, which nobody would write.
// Matrix34::Set3x3 gives what is here, = for all three another function.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9: Set with three floats gives the same 32 lines, = for all three 572.
// 0x0057D640
void camAppCS::UpdateApproach()
{
	float seconds = datTimeManager::GetSeconds();
	DApproach(Camera.d.x, Goal.d.x, AppPosMin, 0.0f, PositionRate.x, AppXZPos * seconds);
	DApproach(Camera.d.y, Goal.d.y, AppPosMin, 0.0f, PositionRate.y, AppYPos * seconds);
	DApproach(Camera.d.z, Goal.d.z, AppPosMin, 0.0f, PositionRate.z, AppXZPos * seconds);
	if (MaxDist != 0.0f)
		UpdateMaxDist();

	Matrix34 camera;
	camera.a.Set(Camera.a);
	camera.b.Set(Camera.b);
	camera.c.Set(Camera.c);
	Matrix34 goal;
	goal.a.Set(Goal.a);
	goal.b.Set(Goal.b);
	goal.c.Set(Goal.c);
	camera.d.Set(ORIGIN);
	goal.d.Set(ORIGIN);
	Vector3 cameraEulers = camera.GetEulers("zxy");
	Vector3 goalEulers = goal.GetEulers("zxy");
	if (cameraEulers.x > 0.5f * PI && goalEulers.x < -0.5f * PI)
		goalEulers.x += 2.0f * PI;
	if (cameraEulers.x < -0.5f * PI && goalEulers.x > 0.5f * PI)
		goalEulers.x -= 2.0f * PI;
	if (cameraEulers.y > 0.5f * PI && goalEulers.y < -0.5f * PI)
		goalEulers.y += 2.0f * PI;
	if (cameraEulers.y < -0.5f * PI && goalEulers.y > 0.5f * PI)
		goalEulers.y -= 2.0f * PI;
	if (cameraEulers.z > 0.5f * PI && goalEulers.z < -0.5f * PI)
		goalEulers.z += 2.0f * PI;
	if (cameraEulers.z < -0.5f * PI && goalEulers.z > 0.5f * PI)
		goalEulers.z -= 2.0f * PI;

	if (LookAt > 0.001f) {
		Matrix34 look;
		look.LookAt(Camera.d, LookAtPosition);
		look.d.Set(ORIGIN);
		Vector3 lookEulers = look.GetEulers("zxy");
		if (cameraEulers.x > 0.5f * PI && lookEulers.x < -0.5f * PI)
			lookEulers.x += 2.0f * PI;
		if (cameraEulers.x < -0.5f * PI && lookEulers.x > 0.5f * PI)
			lookEulers.x -= 2.0f * PI;
		if (cameraEulers.y > 0.5f * PI && lookEulers.y < -0.5f * PI)
			lookEulers.y += 2.0f * PI;
		if (cameraEulers.y < -0.5f * PI && lookEulers.y > 0.5f * PI)
			lookEulers.y -= 2.0f * PI;
		if (cameraEulers.z > 0.5f * PI && lookEulers.z < -0.5f * PI)
			lookEulers.z += 2.0f * PI;
		if (cameraEulers.z < -0.5f * PI && lookEulers.z > 0.5f * PI)
			lookEulers.z -= 2.0f * PI;
		goalEulers = goalEulers * (1.0f - LookAt) + lookEulers * LookAt;
	}

	float xRot = AppXRot != 0.0f ? AppXRot : AppRot;
	DApproach(cameraEulers.z, goalEulers.z, AppRotMin, 0.0f, RotateRate.z, AppRot * seconds);
	DApproach(cameraEulers.x, goalEulers.x, AppRotMin, 0.0f, RotateRate.x, xRot * seconds);
	DApproach(cameraEulers.y, goalEulers.y, AppRotMin, 0.0f, RotateRate.y, AppRot * seconds);
	camera.FromEulers(cameraEulers, "zxy");
	Camera.a.Set(camera.a);
	Camera.b.Set(camera.b);
	Camera.c.Set(camera.c);
}
