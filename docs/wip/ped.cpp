// The function of src/mcped/ped.cpp that does not match yet.
#include "mcped/ped.h"

#include <math.h>
#include "data/random.h"
#include "mcgame/racepeds.h"

// Two instructions differ: the first x is stored before the address of position is pushed and not after it, and there is an fxch before the last
// multiplication (part and direction.z the other way round). 10 variants.
// Several people with the same way do not all start at the same place.
// Another 5: no change.
// 0x00541640
void mcPed::InitControlled(mcPedModelType *type, int variant, mcControlledPed *controlled)
{
	Model.SetType(type);
	Mover.SetControlled(controlled);
	if (variant != mcControlledPed::RandomVariant)
		Model.SetVariant(variant);
	Controlled = controlled;
	Random = irand();
	if (controlled->NumVariants > 1) {
		if (controlled->NumNodes == 1) {
			Vector3 position;
			position.x = ::Random.frand(-5.0f, 5.0f);
			position.y = 0.0f;
			position.z = ::Random.frand(-5.0f, 5.0f);
			position += controlled->Nodes[0].Position;
			Mover.Path.SetPosition(position);
			Mover.Path.SetDirection(controlled->Nodes[0].Direction);
		} else if (controlled->NumNodes == 2) {
			Vector3 direction;
			direction.x = controlled->Nodes[1].Position.x - controlled->Nodes[0].Position.x;
			direction.y = 0.0f;
			direction.z = controlled->Nodes[1].Position.z - controlled->Nodes[0].Position.z;
			Vector3 position(0.0f, 0.0f, 0.0f);
			position.AddScaled(controlled->Nodes[0].Position, direction, ::Random.frand());
			Mover.Path.SetPosition(position);
			Mover.Path.SetDirection(controlled->Nodes[0].Direction);
		}
	}
}
