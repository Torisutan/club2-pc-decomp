// The names are ours. racebase.c fills them in.
#ifndef MCAI_SHORTCUT_H
#define MCAI_SHORTCUT_H

#include "vector/vector2.h"

struct aiShortcutPoint {
	bool Unknown00;
	Vector2 Position;                                    // +0x04
	float Radius;                                        // +0x0C
	float Speed;                                         // +0x10
};

// A way that is not on the roads.
struct aiShortcut {
	int Unknown00;
	int Unknown04;
	int NumPoints;                                       // +0x08
	int Unknown0C;
	aiShortcutPoint *Points;                             // +0x10
};

#endif
