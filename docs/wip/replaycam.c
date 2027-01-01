// Parts of src/mcgame/replaycam.c that are not exact yet. They were tested at their places in that file.

#include "data/args.h"
#include "core/output.h"

// Init: 8 lines differ, all at the start: retail loads car into eax and povCamera into edx, our code povCamera into eax and index into edx.
// 11 variants were tried (the order of the assignments).
// Round 7: 5 more variants without effect.
// 0x0046EDF0
void mcReplayCam::Init(int index, mcCar *car, camViewCS *view, camCarCS *povCamera)
{
	PovCamera = povCamera;
	View = view;
	Car = car;
	UnknownA8 = 0;
	UnknownAC = car;
	Index = index;
	Unknown24 = 0;
	FollowCar = 0;
	Director->Init(index, car, view);
	datArgParser::Get("followcar", 0, FollowCar);

#line 117
	PointCamera = NEW mcReplayPointCS;
	PointTarget.Zero();
	PointCamera->Target = &PointTarget;

#line 126
	mcTrackCS *chase = NEW mcTrackCS;
	chase->CollideFlags = 0x11;
	chase->TrackTo.Set(0.0f, 1.5f, 0.0f);
	chase->Offset.Set(0.0f, 0.2f, 3.5f);
	chase->SetDistances();
	char name[64];
	chase->Init(Car->Sim, formatf(name, sizeof(name), "%s_chase1", "replay"));
	chase->ReverseOn = 0;
	ChaseCamera = chase;
	Unknown9C = 30.0f;
	UnknownA0 = 50.0f;
	Reset();
}
