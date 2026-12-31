#ifndef PH_CONTACTMGR_H
#define PH_CONTACTMGR_H

#include "ph/contact.h"

// Finds the contacts of the last frame again. The class name is in the Midtown Madness 2 linker map, the members are ours.
// The first HashSize contacts are the ends of the lists.
class phContactMgr {
public:
	~phContactMgr();

	void ClearHash();
	int GetHash(int type, int indexA, int indexB, int instA, int instB) const;
	int Find(int list, const phImpact &impact, int index) const;

	int NumContacts;                     // +0x00, with the ends of the lists
	int HashSize;                        // +0x04
	int MaxContacts;                     // +0x08
	phContact *Contacts;                 // +0x0C
	int Unknown10;                       // +0x10
	char *Unknown14;                     // +0x14, elements of 0xA4 bytes
	char Unknown18[0x24];
};

#endif
