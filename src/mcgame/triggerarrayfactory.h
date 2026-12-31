// The file mctriggerarrayfactory.cpp is named in the exe, the class name is a guess from it. The other names are ours. The code is at
// 0x00515AC0 to 0x00515FE0.
#ifndef MCGAME_TRIGGERARRAYFACTORY_H
#define MCGAME_TRIGGERARRAYFACTORY_H

#include "atl/array.h"

class datBaseTokenizer;
class mcTrigger;

// Reads the triggers of a race from its file.
class mcTriggerArrayFactory {
public:
	bool Load(datBaseTokenizer &tokenizer, int count, atArray<mcTrigger *> &triggers);	// 0x00515F50

	atArray<mcTrigger *> *Triggers;                      // +0x00, where the new ones go
};

#endif
