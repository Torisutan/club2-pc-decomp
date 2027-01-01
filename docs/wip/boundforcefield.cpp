// Not exact yet, from src/age/ph/boundforcefield.cpp.
#include "ph/boundforcefield.h"
#include "ph/impact.h"
#include "ph/polygon.h"

// 9 versions. The structure is right (616 lines against 605). Retail loads bound->Vertices again for every corner
// where this keeps it (4 bytes more of locals), keeps the weight and the sum of type 0 in memory and the four totals on the FPU stack, and has other
// orders of terms in the three Transforms. Two things helped: normal is also the vector of the loops, and scale and distance are used again.
// The force on each polygon that faces the field: type 0 goes through the corners, weighted by how far they are outside of the nearest
// point, type 1 takes the middle.
// Round 9: Length2()/DotProduct() in places: 423 lines. All vectors at the top of the function: worse (458).
// 0x005A28D0
bool phBoundForceField::TestImpactGeometry(phImpact *impact)
{
	if (Active) {
		const Matrix34 &matrix = *impact->MatrixB;
		phBoundPolygonal *bound = (phBoundPolygonal *)impact->BoundB;
		Vector3 center;
		matrix.UnTransform(Position, center);
		Vector3 direction(0.0f, 0.0f, 0.0f);
		if (HasDirection)
			matrix.UnTransform3x3(Direction, direction);
		float force = 0.0f;
		float maxInvDistance2 = 1.0f / (MinForceRadius * MinForceRadius);
		int numPolygons = bound->NumPolygons;
		for (int i = 0; i < numPolygons; i++) {
			phPolygon &polygon = bound->Polygons[i];
			Vector3 vertices[4];
			vertices[0] = bound->GetVertices()[polygon.GetVertexIndex(0)];
			int numVertices = polygon.GetNumVertices();
			Vector3 normal;
			normal.Subtract(center, vertices[0]);
			float scale;
			float distance = normal.Dot(polygon.Normal);
			if (distance <= 0.0f)
				continue;
			if (distance >= Radius)
				continue;
			if (HasDirection && direction.Dot(polygon.Normal) > 0.0f)
				continue;
			int j;
			for (j = 1; j < numVertices; j++)
				vertices[j] = bound->Vertices[polygon.GetVertexIndex(j)];
			Vector3 spherePosition, position;
			int index;
			float depth;
			int type = FUN_0060db90(center, Radius, vertices, numVertices, polygon.Normal, spherePosition, position, &index, normal,
				&depth);
			if (type == 3)
				continue;
			switch (ForceType) {
			case 0: {
				float distance2 = distance * distance;
				float closest = Radius - depth;
				float fraction;
				if (closest > distance)
					fraction = distance / closest;
				else
					fraction = 1.0f;
				float sum = 0.0f;
				float totalWeight = 0.0f;
				Vector3 total(0.0f, 0.0f, 0.0f);
				for (j = 0; j < numVertices; j++) {
					normal.Subtract(center, vertices[j]);
					scale = 1.0f / normal.Mag2();
					distance = 1.0f - scale * distance2;
					sum += ::Min(scale, maxInvDistance2) * distance;
					normal.Subtract(vertices[j], position);
					if (type == 2)
						normal.Scale(0.5f);
					float length2 = normal.Mag2();
					if (length2 > distance2)
						normal.Scale(scale = sqrtf(distance2 / length2));
					normal.Add(position, normal);
					total.AddScaled(normal, distance);
					totalWeight += distance;
				}
				distance = 1.0f / totalWeight;
				total.Scale(distance);
				matrix.Transform(total, position);
				matrix.Transform3x3(polygon.Normal, normal);
				force = polygon.Area * ForceCoef * distance * sum * fraction;
				break;
			}
			case 1:
				position.Zero();
				for (j = 0; j < numVertices; j++)
					position.Add(vertices[j]);
				scale = 1.0f / (float)numVertices;
				position.Scale(scale);
				normal.Subtract(center, position);
				normal.Normalize();
				force = normal.Dot(polygon.Normal) * polygon.Area * ForceCoef;
				force = ::Max(force, 0.0f);
				matrix.Transform3x3(polygon.Normal, normal);
				matrix.Transform(position);
				break;
			}
			Vector3 impulse;
			impulse.Scale(normal, force);
			if (HasDirection)
				impulse.Scale(normal.DotProduct(Direction));
			impact->AddForceContact(spherePosition, position, normal, 0.0f, phImpactContact::POINT_FACE, 0, i, impulse, true);
		}
		impact->HasImpulses = true;
		return impact->NumContacts > impact->NumOldContacts;
	}
	return false;
}
