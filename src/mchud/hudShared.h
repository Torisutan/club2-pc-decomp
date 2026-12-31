// The exe has no name for this class. All names here are ours.
#ifndef MCHUD_HUDSHARED_H
#define MCHUD_HUDSHARED_H

#include "data/fileio.h"

// What the elements of one kind have in common: colors, and places in a texture.
class hudShared : public parFileIO {
public:
	hudShared();
	~hudShared();

	virtual const char *GetDirName();

	void LoadOnce(const char *name)
	{
		if (!Loaded) {
			SetName(name);
			Load();
			Loaded = true;
		}
	}

protected:
	bool Loaded;                         // +0x0C
};

#endif
