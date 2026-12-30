// Not exact yet. Belongs in src/age/data/callback.cpp, between the constructor of datCallbackArray and its Call.
#include "data/callback.h"

// Same logic. Retail reads Count, Callbacks and both members of `callback` from memory again in every round of the loop;
// ours reads them once before it. Something in the original loop must have looked like a write to memory to the compiler.
// 0x00614500
void datCallbackArray::Add(const datCallback &callback)
{
	for (int i = 0; i < Count; i++)
		if (Callbacks[i] == callback)
			return;
	Callbacks[Count] = callback;
	Count++;
}
