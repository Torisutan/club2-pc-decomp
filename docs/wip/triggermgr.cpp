// Functions of src/mcgame/triggermgr.cpp that are not exact yet.
#include "../../src/mcgame/triggermgr.cpp"

// 10 variants. The exe keeps this in ebp and on the stack and takes ebp for the vtable of the trigger as well; ours keeps this in a
// register of its own and puts the vtable on the stack.
// 0x00515860
void mcTriggerMgr::TestPlayer(int player)
{
	int count = Triggers.GetCount();
	for (int i = 0; i < count; i++) {
		mcTrigger *trigger = Triggers[i];
		if (trigger->PlayerTriggered && trigger->State == mcTrigger::STATE_WAITING && PLAYERMGR->IsValid(player)) {
			if (trigger->Test(GetPlayer(player))) {
				AddActive(trigger);
				Displayf("Trigger %d is Activated by Player %d ", i, player);
			}
		}
	}
}
