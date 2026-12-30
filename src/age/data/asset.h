#ifndef DATA_ASSET_H
#define DATA_ASSET_H

class Stream;

class datAssetManager {
public:
	Stream *Open(const char *dir, const char *name, const char *extension, bool binary, bool readOnly);
	bool Exists(const char *dir, const char *name, const char *extension);
};

extern datAssetManager *ASSETP;

#endif
