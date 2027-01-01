// The rest of src/mcai/ambientwheel.cpp.
#include "mcai/ambientvehicle.h"
#include "data/timemgr.h"
#include "ph/intersection.h"

// Not exact: 28 lines, all x87 order: the operands of two dot products are swapped, retail keeps Compression and speed on the stack until after the force is computed, and the last product is one step earlier. 6 versions tried.
// Round 8: DotProduct for rolling leaves 24 lines.
// Round 10, 7 more (Dot for the normal, the spring force written inline, a local for the load, ?: for the speed): still 24 lines.
// 0x004F8770
void aiAmbientWheel::Update(const phIntersection &hit, const Vector3 &start, bool steers, bool trailer)
{
	const Matrix34 &matrix = !trailer ? Vehicle->Matrix : Vehicle->Trailer->Inst.Matrix;
	const aiAmbientVehicleType *type = Vehicle->Type;
	if (hit.Inst) {
		const Vector3 &position = hit.Position;
		// The speed of the road under the tire, without that of the turning wheel.
		Vector3 slip;
		InertialCS->GetLocalVelocity(position, slip, 0);
		if (steers) {
			Vector3 direction;
			Vehicle->GetWheelDirection(direction);
			matrix.Transform3x3(direction);
			Vector3 rolling;
			rolling.Scale(direction, slip.DotProduct(direction));
			slip.Subtract(rolling);
		} else {
			Vector3 rolling;
			rolling.Scale(matrix.c, Vehicle->Speed);
			slip.Add(rolling);
		}
		const Vector3 &normal = hit.Normal;
		slip.Cross(normal);
		slip.Cross(normal);

		float lastCompression = Compression;
		Vector3 offset;
		offset.Subtract(position, start);
		Compression = offset.Dot(matrix.b);
		float speed = (Compression - lastCompression) * datTimeManager::GetInvSeconds();
		if (lastCompression == 0.0f)
			speed = 0.0f;
		Vector3 force;
		force = normal;
		force.Scale(matrix.b.Dot(normal) * (type->SuspensionSpring * Compression + type->SuspensionDamper * speed));
		force.y += Vehicle->GetWheelWeight(trailer);
		InertialCS->ApplyForce(force, position, true);
		if (Compression > type->SuspensionTravel) {
			force = normal;
			force.Scale(Compression - type->SuspensionTravel);
			InertialCS->Push(force, Vector3(0.0f, 0.0f, 0.0f), -1);
		}

		float lastStretch = Stretch;
		Stretch = slip.Mag() * datTimeManager::GetSeconds();
		if (Stretch > type->TireStretch) {
			Stretch = type->TireGrip * type->TireStretch;
			IsSkidding = true;
		} else if (Stretch < -type->TireStretch) {
			Stretch = -(type->TireGrip * type->TireStretch);
			IsSkidding = true;
		} else {
			IsSkidding = false;
		}
		force.Normalize(slip);
		float stretchSpeed = (Stretch - lastStretch) * datTimeManager::GetInvSeconds();
		force.Scale(type->TireSpring * Stretch - stretchSpeed * type->TireDamper);
		InertialCS->ApplyForce(force, position, true);
	} else {
		if (Compression > 0.0f)
			Compression -= datTimeManager::GetSeconds() * matrix.b.y;
		IsSkidding = false;
	}

	if (Compression > type->SuspensionTravel)
		Compression = type->SuspensionTravel;
	else if (Compression < -type->SuspensionTravel)
		Compression = -type->SuspensionTravel;
}
