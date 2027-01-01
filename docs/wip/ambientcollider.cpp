// Functions of src/mcai/ambientcollider.cpp that are not exact yet.
#include "../../src/mcai/ambientcollider.cpp"

// 10 variants. The same code, but retail keeps vehicle in ebx and trailerMatrix in ebp, and the walking pointer of WheelPositions is another member.
// 0x004E99C0
void aiAmbientCollider::Virtual04()
{
	aiAmbientVehicle *vehicle = Vehicle;
	bool hasTrailer = vehicle->Trailer != 0;
	const aiAmbientVehicleType *type = vehicle->Type;
	int numWheels = type->NumWheels;
	int numHits = 0;
	int i;
	if (vehicle->Matrix.b.y > 0.0f || hasTrailer) {
		const Matrix34 *trailerMatrix = 0;
		if (hasTrailer)
			trailerMatrix = &vehicle->Trailer->Inst.Matrix;
		for (i = 0; i < numWheels; i++) {
			if (Wheels[i].IsUnused)
				continue;
			Vector3 position(type->WheelPositions[i].x, 0.0f, type->WheelPositions[i].z);
			phSegment &segment = Segments[numHits];
			if (IsTrailerWheel(i)) {
				if (i >= type->NumWheels - 2)
					position.z = 0.0f;
				trailerMatrix->Transform(position, WheelStarts[numHits]);
				segment.StartPos = trailerMatrix->b;
			} else {
				vehicle->Matrix.Transform(position, WheelStarts[numHits]);
				segment.StartPos = vehicle->Matrix.b;
			}
			segment.EndPos = segment.StartPos;
			segment.StartPos.Scale(0.5f);
			segment.StartPos.Add(WheelStarts[numHits]);
			segment.EndPos.Scale(-(type->SuspensionTravel + 0.05f));
			segment.EndPos.Add(WheelStarts[numHits]);
			numHits++;
		}
		Matrix34 box = vehicle->Matrix;
		Vector3 center = type->BoundCenter;
		box.Transform(center);
		box.d = type->BoundHalfSize;
		PHLEVEL->TestSegments(numHits, SegmentPointers, &center, type->BoundRadius, &box, HitPointers, Vehicle, 0x11);
		int hit = 0;
		for (i = 0; i < numWheels; i++) {
			if (!Wheels[i].IsUnused) {
				Wheels[i].Update(Hits[hit], WheelStarts[hit], i < 2, IsTrailerWheel(i));
				hit++;
			}
		}
	}
	int hit = 0;
	for (i = 0; i < numWheels; i++) {
		if (!Wheels[i].IsUnused) {
			Vector3 position = Hits[hit].Position;
			position.y += 0.1f;
			Tracks[i].Update(position, Hits[hit].Normal, Wheels[i].IsSkidding ? lvlTrackTire : lvlTrackNone);
			hit++;
		}
	}
	FramesToSend = (FramesToSend + 1) % Unknown00662C48;
	if (FramesToSend == 0 && NETMGR->GetMyIndex() == 0)
		NETMGR->SendAmbientPosition(Vehicle->GetIndex(), OwnInertialCS.GetMatrix().d);
	Time += datTimeManager::GetSeconds();
}
