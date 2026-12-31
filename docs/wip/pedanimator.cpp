// The function of src/mcped/pedanimator.cpp that does not match yet.
#include "mcped/pedbrain.h"

#include "cranimation/animation.h"
#include "data/timemgr.h"
#include "mcped/pedmodel.h"

// Only the choice of step differs: the exe has Speed on the stack before it compares and replaces it by count, here each branch
// loads its own value. 11 variants.
// 0x00542840
void mcPedAnimator::Update(mcPedModelType *type)
{
	const crAnimation *animation = type->Data->GetAnimation(Animation);
	Speed = datTimeManager::GetSeconds() * 30.0f;
	if (animation) {
		float count = animation->FrameCount;
		float step = count < Speed ? count : Speed;
		if (Speed + Frame >= count) {
			if (Loop)
				Frame = step + Frame - count;
			Finished = true;
		} else {
			Finished = false;
			Frame = step + Frame;
		}
	}
}
