#include "mcui/smoke.h"
#include "data/timemgr.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"

// Right size. The two operands of an addition and of three multiplications have changed places (right and left in the first Add,
// spread.y * viscosity, CellSize * MaxVelocity twice). About 22 versions.
// Round 7: 4 more variants without effect.
// 0x0045CB40
void mcUiSmoke::Cell::Move(const mcUiSmoke *smoke, const Cell *old)
{
	const Cell *left = old - 1;
	const Cell *right = old + 1;
	const Cell *below = old - smoke->Columns;
	const Cell *above = old + smoke->Columns;

	float a = old->Velocity.x + left->Velocity.x;
	float b = right->Velocity.x + old->Velocity.x;
	float cross = (above->Velocity.x + old->Velocity.x) * (right->Velocity.y + old->Velocity.y);
	float lastCross = (below[1].Velocity.y + below->Velocity.y) * (below->Velocity.x + old->Velocity.x);
	Vector2 force;
	force.x = a * a - b * b + lastCross - cross;
	a = old->Velocity.y + below->Velocity.y;
	b = above->Velocity.y + old->Velocity.y;
	lastCross = (above[-1].Velocity.x + left->Velocity.x) * (left->Velocity.y + old->Velocity.y);
	force.y = a * a - b * b + lastCross - cross;
	force.Scale(smoke->InvCellSize * 0.25f);

	Vector2 spread;
	spread.Add(right->Velocity, left->Velocity);
	spread.Add(above->Velocity);
	spread.Add(below->Velocity);
	spread.x -= old->Velocity.x * 4.0f;
	spread.y -= old->Velocity.y * 4.0f;
	float viscosity = smoke->Viscosity * smoke->InvCellSize * smoke->InvCellSize * 0.01f;
	force.x += viscosity * spread.x;
	force.y += viscosity * spread.y;

	float flowHeat = ((left->Temperature + old->Temperature) * left->Velocity.x - (right->Temperature + old->Temperature) * old->Velocity.x +
		(below->Temperature + old->Temperature) * below->Velocity.y - (above->Temperature + old->Temperature) * old->Velocity.y) *
		smoke->InvCellSize * 0.5f;
	float spreadHeat = (above->Temperature + below->Temperature + right->Temperature + left->Temperature - old->Temperature * 4.0f) *
		smoke->ThermalDiffusion * smoke->InvCellSize * smoke->InvCellSize;
	Temperature = (flowHeat + spreadHeat) * datTimeManager::GetSeconds() + old->Temperature;
	force.y += ((above->Temperature + old->Temperature) * 0.5f - smoke->TemperatureAmbient) * smoke->ThermalBuoyancy;

	Vector2 flow, sum;
	flow.Add(left->TexCoord, old->TexCoord);
	flow.Scale(left->Velocity.x);
	sum.Add(right->TexCoord, old->TexCoord);
	flow.AddScaled(sum, -old->Velocity.x);
	sum.Add(below->TexCoord, old->TexCoord);
	flow.AddScaled(sum, below->Velocity.y);
	sum.Add(above->TexCoord, old->TexCoord);
	flow.AddScaled(sum, -old->Velocity.y);
	TexCoord.AddScaled(old->TexCoord, flow, datTimeManager::GetSeconds() * smoke->InvCellSize * 0.5f);
	Velocity.AddScaled(old->Velocity, force, datTimeManager::GetSeconds());
	if (sqrtf(Velocity.Mag2()) > smoke->CellSize * smoke->MaxVelocity) {
		Velocity.Normalize();
		Velocity.Scale(smoke->CellSize * smoke->MaxVelocity);
	}
}

// 6 lines: the exe loads the scale of center and multiplies it by y, here y is multiplied by it in memory. About 22 versions.
// Round 7: 17 more variants without effect.
// 0x0045D9F0
void mcUiSmoke::DrawVelocities()
{
	gfxViewport *lastViewport = gfxPipeline::m_Viewport;
	gfxPipeline::SetViewport(GridViewport);
	GridViewport->SetWindow(X, Y, DisplayWidth, DisplayHeight, -1.0f, 1.0f);
	gfxRenderState::SetTexture(0);
	Vector3 center;
	center.Set((float)(Columns - 1), (float)(Rows - 1), 0.0f);
	center.Scale(CellSize * 0.5f);
	for (int x = 1; x < Columns - 1; x++) {
		for (int y = 1; y < Rows - 1; y++) {
			const Cell &cell = Cells[y * Columns + x];
			Vector3 start;
			start.x = x;
			start.y = y;
			start.z = 0.0f;
			start.Scale(CellSize);
			start.Subtract(center);
			Vector3 end;
			end.x = start.x + cell.Velocity.x;
			end.y = start.y + cell.Velocity.y;
			end.z = 0.0f;
			vglBegin(gfxLines, 2);
			vglColor(0xffffffff);
			vgl_VERTEX_VCT1(start.x, start.y, start.z);
			vgl_VERTEX_VCT1(end.x, end.y, end.z);
			vglEnd();
		}
	}
	gfxPipeline::SetViewport(lastViewport);
}
