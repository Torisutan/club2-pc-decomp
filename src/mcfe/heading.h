// The class name is that of its base in the exe. The file name and the names are ours. Only what other files use is declared.
#ifndef MCFE_HEADING_H
#define MCFE_HEADING_H

#include "mcui/heading.h"

// The title of a page in the colors of the front end.
class mcFeHeading : public mcUiHeading {
public:
	mcFeHeading(const char *name, const char *text, int priority);	// 0x00448140
	~mcFeHeading();

	virtual void Update();                               // 0x00448240

	void SetIgnoresMessageMode(bool on) { IgnoresMessageMode = on; }

private:
	bool IgnoresMessageMode;             // +0xC0
};

#endif
