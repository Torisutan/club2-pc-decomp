// Parts of src/mcgame/CameraMan.cpp that are not exact yet. They were tested at their places in that file.

// UpdateMove: 8 lines differ, only the x87 stack: retail keeps the part of the way and the y distance on it until the three products are made.
// 10 variants were tried (Scale and Add, AddScaled, operators, more or fewer local variables).
// 0x00471D60
bool mcCameraMan::UpdateMove()
{
	float seconds = datTimeManager::GetSeconds();
	if (MoveSpeed < MaxMoveSpeed)
		MoveSpeed = Min(MaxMoveSpeed, seconds * MoveAcceleration + MoveSpeed);
	Matrix34 &camera = View->Current->Camera;
	Vector3 offset;
	offset.Subtract(MoveGoal, camera.d);
	float distance = offset.Mag();
	if (distance > MoveDist) {
		Vector3 position;
		position.Scale(offset, seconds * MoveSpeed / distance);
		position.Add(camera.d);
		camera.LookAt(position, Car->Matrix.d);
		return true;
	}
	Moving = false;
	return true;
}

// GetPoint: one instruction differs: "fadd Center.y" stands one push earlier in retail. 10 variants were tried.
// Round 7: 8 more variants without effect (Set(a + b) too).
// 3 more (y as a named float, height += Center.y): no change.
// 0x004723D0
void mcCameraEllipsoid::GetPoint(const Matrix34 &target, const phInst *ignore, const Matrix34 *matrix, Vector3 &point)
{
	Vector3 offset(target.d.x - Center.x, 0.0f, target.d.z - Center.z);
	float radius2 = Radius * Radius;
	bool outside = offset.x * offset.x + offset.z * offset.z > radius2;
	if (outside) {
		offset.Normalize();
		offset.Scale(Radius);
	}
	if (matrix)
		matrix->Transform(offset);
	float height = 0.0f;
	if (!outside) {
		float rest = radius2 - (offset.x * offset.x + offset.z * offset.z);
		if (rest < 0.0f)
			rest = 0.0f;
		height = sqrtf(rest / radius2) * Height;
	}
	Vector3 to;
	to.x = offset.x + Center.x;
	to.z = offset.z + Center.z;
	to.y = height + Center.y;
	Vector3 from = target.d;
	from.AddScaled(target.b, 0.5f);
	from.y += 1.5f;
	Vector3 position = from;
	Probed = ProbeLargeCamera(ignore, point, position, to);
	if (Probed)
		Displayf("Ellispsoid Param Got Probed");
}
