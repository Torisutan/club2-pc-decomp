// Parts of src/mcgame/cameraform.cpp that are not exact yet. They were tested at their places in that file.

#include "mcai/trafficcontrol.h"
#include "mcai/trafficlight.h"

// FormRoadEllipsoidCamera: one addition loads its operands in the other order; retail has "fld center.y", "fadd CameraHeight".
// 10 variants were tried.
// Round 7: 4 more variants without effect.
// 0x00473250
bool mcMovieDirector::FormRoadEllipsoidCamera(int road, mcCameraEllipsoid &ellipsoid)
{
	aiRoad *r = RAILNETWORK->GetRoad(road);
	int longest = r->FindLongestRail();
	if (longest == 0xffff)
		return false;
	aiRail *rail = RAILNETWORK->GetRail(longest);
	float height = (RAILNETWORK->Nodes[rail->EndNode].Position.y + RAILNETWORK->Nodes[rail->StartNode].Position.y) * 0.5f;
	Vector3 center(r->Center.x, height, r->Center.y);
	aiRouter *router = RAILNETWORK->Router;
	unsigned short closest = router->FindRail(center, FLT_MAX);
	if (closest == 0xffff) {
		Warningf("FormRoadEllipsoidCamera :: cnClosestRail could not be found");
		return false;
	}
	float radius = Min(RAILNETWORK->GetRail(closest)->Length * 0.1f, EllipsoidRadius);
	Vector3 position = center;
	position.y += CameraHeight;
	Vector3 goal = position;
	goal.y += ellipsoid.Height;
	Vector3 probed;
	ProbeLargeCamera(Car, probed, position, goal);
	if (probed.y < position.y)
		return false;
	ellipsoid.Radius = radius;
	ellipsoid.Height = probed.y - position.y;
	ellipsoid.Center = position;
	return true;
}

// FormIntersectionDolly: retail expands Dist here and loads LargeCameraRadius before it; ours calls it. With offset.Mag() it is expanded,
// but the constant comes last and the frame is 4 bytes larger. All before it is exact. 10 variants were tried.
// 0x00473570
bool mcMovieDirector::FormIntersectionDolly(int road, mcCameraDolly &dolly)
{
	short index = RAILNETWORK->RoadControls[(unsigned short)road];
	if (index != 0xff) {
		aiTrafficControl *group = RAILNETWORK->GetTrafficControl(index);
		short count = group->Count;
		if (count > 1) {
			int i = LocalRandom.irand() % count;
			short firstIndex = group->Indices[i];
			short secondIndex = group->Indices[(i + 1) % count];
			aiTrafficLight *first = RAILNETWORK->GetTrafficLight(firstIndex);
			aiTrafficLight *second = RAILNETWORK->GetTrafficLight(secondIndex);
			if (!(first->State & aiTrafficLight::FLAG_STOP_SIGN) && !(second->State & aiTrafficLight::FLAG_STOP_SIGN)) {
				Matrix34 from;
				first->GetGlowMatrix(from, FirstPart);
				Matrix34 to;
				second->GetGlowMatrix(to, FirstPart);
				Vector3 offset;
				offset.Subtract(to.d, from.d);
				float margin = LargeCameraRadius / to.d.Dist(from.d);
				Vector3 start;
				start.AddScaled(from.d, offset, margin);
				Vector3 end;
				end.AddScaled(from.d, offset, 1.0f - margin);
				dolly.Set(start, end);
				return true;
			}
		}
	}
	return FormRoadDolly(road, dolly);
}
