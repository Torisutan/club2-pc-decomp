// aiStateDrive::GetGoal, 15 variants. 5 lines of 88 differ: retail multiplies both parts of way by 0.45 before it stores the first.
// Another 5: no change.
// Round 9: 2 variants: no change.
// 0x004BAFB0
bool aiStateDrive::GetGoal(Vector3 &position, Vector3 &direction, float &speed)
{
	Update();
	if (!AtEnd) {
		aiSteerPlace place = Spheres[0].Place;
		position.Set(place.Center.x, 0.0f, place.Center.y);
		if (NumSpheres > 1) {
			aiSteerPlace first = Spheres[0].Place;
			aiSteerPlace second = Spheres[1].Place;
			Vector2 way;
			way.Subtract(second.Center, first.Center);
			way.Normalize();
			direction.Set(way.x * 0.45f, 0.0f, way.y * 0.45f);
		} else {
			direction.Set(Brain->GetBackward());
			direction.Normalize();
			direction.Scale(0.45f);
		}
		speed = 250.0f * 0.44704f;
		return true;
	}
	return false;
}
