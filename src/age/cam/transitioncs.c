#include "cam/transitioncs.h"
#include "cam/viewcs.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "gfx/viewport.h"
#include "vector/mathutil.h"
#include "vector/vector4.h"

// 0x0057C6D0
camTransitionCS::camTransitionCS()
{
	Camera.Identity();
	View = 0;
	From = 0;
	To = 0;
	Next = 0;
	Amount = 0.0f;
	Goal = 0.0f;
	Time = 0.0f;
}

// 0x0057C740
camTransitionCS::~camTransitionCS()
{
}

// 0x0057C750
void camTransitionCS::Reset()
{
	Camera.Identity();
	From = 0;
	To = 0;
	Next = 0;
	Amount = 0.0f;
	Goal = 0.0f;
	Time = 0.0f;
}

// 0x0057C7A0
void camTransitionCS::ForceMatrixDelta(const Vector3 &delta)
{
	From->ForceMatrixDelta(delta);
	To->ForceMatrixDelta(delta);
	camBaseCS::ForceMatrixDelta(delta);
}

// 0x0057C7D0
void camTransitionCS::StartTransition()
{
	if (!To) {
		View->SetCam(From);
		return;
	}
	if (View->Type == camViewCS::TransitionCut || View->Time == 0.0f) {
		View->SetCam(To);
		return;
	}
	Amount = 0.0f;
	Goal = From->GetBlendGoal();
	Time = View->Time;
	To->Reset();
	To->Update();
	Camera.Set(From->Camera);
}

// 0x0057C860
void camTransitionCS::StartNextTransition()
{
	if (To == Next) {
		View->SetCam(To);
		return;
	}
	From = To;
	To = Next;
	Next = 0;
	StartTransition();
}

// 0x0057C8A0
void camTransitionCS::ReverseTransition()
{
	camBaseCS *from = From;
	Goal = from->GetBlendGoal();
	Time = View->Time * Amount;
	From = To;
	To = from;
	Amount = 1.0f - Amount;
}

// 0x0057CF90
void camTransitionCS::NewTransition(camBaseCS *from, camBaseCS *to)
{
	if (from == to)
		return;
	From = from;
	Next = 0;
	from->View = View;
	To = to;
	to->View = View;
	View->SetCam(this);
	StartTransition();
}

// 0x0057CFE0
void camTransitionCS::NextTransition(camBaseCS *next)
{
	if (Next == To)
		return;
	if (Next == From) {
		ReverseTransition();
		Next = 0;
		return;
	}
	Next = next;
}
