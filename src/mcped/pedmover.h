// mcPedMover is in a message of the exe. The other names are ours. Only what other files use is declared, but for the sizes.
#ifndef MCPED_PEDMOVER_H
#define MCPED_PEDMOVER_H

#include "vector/vector3.h"

class mcPed;
struct mcControlledPed;

// The way that a person walks, from one node to the next.
class mcPedPath {
public:
	mcPedPath();                                         // 0x00546C20

	int GetNode() const;                                 // 0x005D3E30, the index of the next one, a guess
	void SetPosition(const Vector3 &position);           // 0x00546D10
	void SetDirection(const Vector3 &direction);         // 0x00546D40

	int Node;                                            // +0x00
	char Unknown04[0x24];
};

// Moves a person.
class mcPedMover {
public:
	mcPedMover();                                        // 0x00543410
	~mcPedMover();                                       // empty

	void SetControlled(mcControlledPed *controlled);     // 0x005434A0
	void Remove();                                       // 0x005434C0
	void RemoveControlled();                             // 0x00543680
	bool Start(unsigned short rail, float part);         // 0x00544360, somewhere on a rail
	bool StartControlled(mcControlledPed *controlled);   // 0x00544C90
	void SkipStart();                                    // 0x005451D0

	mcPed *Ped;                                          // +0x00
	char Unknown04[0x5C];
	Vector3 Direction;                                   // +0x60
	int Unknown6C[4];
	float Speed;                                         // +0x7C
	int Unknown80;
	mcPedPath Path;                                      // +0x84
};

#endif
