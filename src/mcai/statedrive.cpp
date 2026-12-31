// The file name is in the exe. aiStateDrive is in the messages of pathfind.cpp and steersource.cpp; the other names are ours.
#include "mcai/state.h"
#include "core/new.h"
#include "mcai/brain.h"
#include "mcai/steersources.h"
#include "vector/mathutil.h"

// 0x004BAE40
aiStateDrive::aiStateDrive(aiBrain *brain) : aiStateSteer(brain)
{
#line 43
	GraphSource = NEW aiSteerSourceGraph(brain->PathGraph);
	Source = GraphSource;
	Clear(true);
}

// 0x004BAEB0
aiStateDrive::~aiStateDrive()
{
}

// 0x004BAEC0
void aiStateDrive::Restart()
{
	Start(true);
}

// 0x004BAED0
void aiStateDrive::Rewind()
{
	if (GraphSource) {
		GraphSource->Rewind(Brain->GetPosition());
		Start(false);
	}
}

// 0x004BAF00
void aiStateDrive::SetPathGraph(aiPathGraph *pathGraph)
{
	GraphSource->SetPathGraph(pathGraph);
}

// 0x004BAF10
void aiStateDrive::Enter()
{
	aiStateSteer::Enter();
}

// 0x004BAF20
bool aiStateDrive::GetSpheres(aiSteerSpheres &spheres, float &speed)
{
	Update();
	if (!AtEnd) {
		int count = Min(NumSpheres, (int)MaxSpheres);
		if (HasLast) {
			spheres.HasLast = true;
			spheres.Last.Copy(Last);
		} else {
			spheres.HasLast = false;
		}
		for (int i = 0; i < count; i++)
			spheres.Next[i].Copy(Spheres[i]);
		spheres.NumNext = count;
		speed = 250.0f * 0.44704f;
		return true;
	}
	return false;
}

