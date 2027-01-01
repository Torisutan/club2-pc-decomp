// Not exact yet, from src/age/ph/contactmgr.cpp.
#include "ph/contactmgr.h"

// phContactMgr::CalcNextOverSamples: ebx and ebp are the other way round, and retail keeps contact->B in a register of its own
// that goes through the loop. 14 variants.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 9 (3 more): a reference to contact->B (25 lines), contact from Contacts[i] (96).
// 0x00593990
void phContactMgr::CalcNextOverSamples()
{
	phContact *contact = Contacts;
	Vector3 velocityA;
	Vector3 velocityB;
	Vector3 velocity;
	Vector3 force;
	Matrix34 gradient;
	float unused;
	for (int i = 0; i < NumContacts; i++, contact++) {
		if (contact->Next != phContact::NONE && contact->State != phContact::NONE && contact->State != phContact::OLD) {
			contact->A.GetLocalVelocity(*contact, velocityA);
			contact->B.GetLocalVelocity(*contact, velocityB);
			velocity.Subtract(velocityA, velocityB);
			bool isFirst = contact->State == phContact::STARTED;
			if (!contact->CalcContactForce(0, 0, velocity, velocityA, velocityB, isFirst, force, gradient, &unused, GetCMSeconds(),
				GetCMInvSeconds())) {
				if (contact->Handle) {
					*contact->Handle = phContact::NONE;
					contact->Handle = 0;
				}
				contact->State = phContact::OLD;
			} else {
				contact->A.ApplyForce(force, *contact, gradient);
				force.Negate();
				contact->B.ApplyForce(force, *contact, gradient);
				contact->State = phContact::HELD;
			}
		}
	}
}

// phContactMgr::RemoveHeldContact: the shape is right, the registers of the first loop differ. 11 variants.
// 0x00593CA0
void phContactMgr::RemoveHeldContact(int index)
{
	phHeldContact *held = &HeldContacts[index];
	for (int i = 0; i < held->NumContacts; i++) {
		if (held->Contacts[i] != phContact::NONE)
			Contacts[held->Contacts[i]].Handle = 0;
	}
	held->IdA = 0;
	NumHeldContacts--;

	// Those that follow and could not have their own place move up.
	int empty = index;
	for (;;) {
		index++;
		if (index >= MaxHeldContacts)
			index = 0;
		phHeldContact *next = &HeldContacts[index];
		if (!next->IdA)
			return;
		int hash = next->Hash;
		if (empty < index ? hash <= empty || index < hash : index < hash && hash <= empty) {
			phHeldContact *to = &HeldContacts[empty];
			*to = *next;
			for (int i = 0; i < to->NumContacts; i++) {
				if (next->Contacts[i] != phContact::NONE)
					Contacts[to->Contacts[i]].Handle = &to->Contacts[i];
			}
			next->IdA = 0;
			empty = index;
		}
	}
}
