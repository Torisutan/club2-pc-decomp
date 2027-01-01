// Functions of src/mceffects/chunks.cpp that are not exact yet.
#include "mceffects/chunks.h"
#include "core/new.h"
#include "core/output.h"
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/edgemodel.h"
#include "gfx/model.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "mclevel/glows.h"
#include "vector/matrix34.h"

// 11 variants: one lea stands one instruction later than in the exe.
// 4 more (sums the other way round, named, member by member): no change or worse.
// Round 11, 7 more (constructors: no change; Add, from.x, to first: worse).
// 0x005044E0
void mcTracers::Update(float seconds)
{
	ActiveCount = 0;
	for (int i = 0; i < Num; i++) {
		States[i].Life -= seconds;
		if (States[i].Life <= 0.0f) {
			Transforms[i].Position.Set(0.0f, -1000.0f, 0.0f);
		} else {
			States[i].Velocity.y -= seconds * 9.8f;
			mcChunkVector step;
			step.Set(States[i].Velocity.x * seconds, States[i].Velocity.y * seconds, States[i].Velocity.z * seconds);
			Transforms[i].Position.Add(step);

			Vector3 from, to;
			from.Set(Transforms[i].Position.GetX(), Transforms[i].Position.GetY(), Transforms[i].Position.GetZ());
			to.Set(Transforms[i].Position.GetX() + States[i].Velocity.x, Transforms[i].Position.GetY() + States[i].Velocity.y,
				Transforms[i].Position.GetZ() + States[i].Velocity.z);
			Matrix34 matrix;
			matrix.LookAt(from, to);
			Quaternion rotation;
			rotation.FromMatrix34(matrix);
			Transforms[i].Rotation = mcChunkRotation(rotation);
			ActiveCount++;
		}
	}
}

// 10 variants: y and z of the second point are added the other way round (velocity + position), then the two stores move.
// 4 more (the same as in Update): no change or worse.
// 0x00504730
void mcTracers::DrawLines()
{
	gfxRenderState::SetTexture(Texture);
	vglColor(0xff7f7f7f);
	for (int i = 0; i < Num; i++) {
		if (States[i].Life > 0.0f) {
			Vector3 from, to;
			from.Set(Transforms[i].Position.GetX(), Transforms[i].Position.GetY(), Transforms[i].Position.GetZ());
			to.Set(Transforms[i].Position.GetX() + States[i].Velocity.x, Transforms[i].Position.GetY() + States[i].Velocity.y,
				Transforms[i].Position.GetZ() + States[i].Velocity.z);
			Matrix34 matrix;
			matrix.LookAt(from, to);
			matrix.a.Scale(3.0f);
			matrix.b.Scale(3.0f);
			matrix.c.Scale(3.0f);
			gfxRenderState::SetWorld(matrix);
			vglBegin(gfxLines, 2);
			vglTexCoord2f(0.0f, 0.5f);
			vgl_VERTEX_VCT1(0.0f, 0.0f, -1.0f);
			vglTexCoord2f(1.0f, 0.5f);
			vgl_VERTEX_VCT1(0.0f, 0.0f, 1.0f);
			vglEnd();
			GLOWS->AddGlow(matrix, Vector4(0.75f, 0.75f, 0.2f, 0.125f), 1.0f, false, 2, 0, 0, 0);
		}
	}
}
