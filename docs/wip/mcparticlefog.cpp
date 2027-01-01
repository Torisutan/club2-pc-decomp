// Functions of src/mceffects/mcparticlefog.cpp that are not exact yet.
#include "../../src/mceffects/mcparticlefog.cpp"
#include "mceffects/halton.h"
#include "vector/vector2.h"

// 3 instructions stand elsewhere (two fadd with Center come one or two instructions earlier in the exe), 10 variants.
// Another 3: no change.
// Round 9: +=, Add(a, b): no change; position + Center is worse.
// 0x0050A040
void mcParticleFog::Place()
{
	rtHalton halton[3];
	halton[0].Init(1, 2);
	halton[1].Init(1, 3);
	halton[2].Init(1, 5);
	for (int i = 0; i < Count; i++) {
		float u = halton[0].GetNum();
		float v = halton[1].GetNum();
		float height = halton[2].GetNum();
		Vector2 point;
		SampleDisk(u, v, point);
		Vector3 position;
		position.x = point.x * Size.x;
		position.y = height * Size.y;
		position.z = point.y * Size.z;
		position.RotateY(Angle);
		position.Add(Center);
		Particles[i].Init(position);
		Sprites[i].Position = position;
		Sprites[i].Size = 7.5f;
		Frames[i].Angle = 0;
		Frames[i].Frame = 0;
	}
}
