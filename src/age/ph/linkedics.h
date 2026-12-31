// The file name linkedics.cpp is in the exe. The names are ours. Only what the ragdolls use is declared.
#ifndef PH_LINKEDICS_H
#define PH_LINKEDICS_H

#include "ph/collider.h"
#include "vector/transform.h"

class phLink;

// The parts of an object with joints.
class phLinkedBody {
public:
	phLinkedBody();
	~phLinkedBody();
	void Kill();

	phLink **Links;                      // +0x00
	int Unknown04;
	int Unknown08;
	int *BoundLinks;                     // +0x0C, the link of each bound, or -1
	int NumLinks;                        // +0x10
};

class phLinkedICS : public phInertialCS {
public:
	phLinkedICS();

	void Init(int maxLinks);
	void SetBody(phLinkedBody *body);
	void SetLink(int link, const Transform &transform);

	phLinkedBody *Body;                  // +0x1AC
	void *LinkStates;                    // +0x1B0
	Transform Inverse;                   // +0x1B4
	Transform Unknown1D0;
	bool Unknown1EC;
	bool Unknown1ED;
	bool Unknown1EE;
	int MaxLinks;                        // +0x1F0
};

#endif
