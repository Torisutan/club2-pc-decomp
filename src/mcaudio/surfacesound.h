// The name of mcSurfaceSoundListEntry and the text keywords are in the exe, the other names are ours.
#ifndef MCAUDIO_SURFACESOUND_H
#define MCAUDIO_SURFACESOUND_H

#include "data/fileio.h"

// What a wheel sounds like on one kind of surface.
class mcSurfaceSoundListEntry : public parFileIO {
public:
	enum { NameSize = 32 };

	mcSurfaceSoundListEntry();
	~mcSurfaceSoundListEntry();

	virtual void FileIO(datParser &parser);
	virtual const char *GetDirName() { return "tune/audio"; }
	virtual const char *GetClassName();

	char DriveSample[NameSize];      // +0x0C
	char SkidSample[NameSize];       // +0x2C
	float SkidVolume;                // +0x4C
	char OneShotSample[NameSize];    // +0x50
};

// The sounds of all surfaces.
class mcSurfaceSoundList {
public:
	enum { MaxSurfaces = 13 };

	mcSurfaceSoundList();
	~mcSurfaceSoundList();

	void Load(const char *variant);
	mcSurfaceSoundListEntry *Get(int surface);

	static void Create();
	static void Destroy();

	static mcSurfaceSoundList *Instance;

private:
	mcSurfaceSoundListEntry *Entries[MaxSurfaces];
};

#endif
