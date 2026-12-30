// Names: coreFileMethods in mc2hook, mc2hook/age/core/file.h (MIT).
#ifndef CORE_FILE_H
#define CORE_FILE_H

struct corePagingInfo;

typedef void (*coreEnumFilesCallback)(const char *name, bool isFolder, void *data);

// The functions a Stream uses to reach its file: disk, memory, an archive, another computer.
struct coreFileMethods {
	int (*Open)(const char *name, bool readOnly);
	int (*Create)(const char *name);
	int (*Read)(int handle, void *data, int size);
	int (*Write)(int handle, const void *data, int size);
	int (*Seek)(int handle, int offset, int whence);
	int (*Close)(int handle);
	int (*EnumFiles)(const char *path, coreEnumFilesCallback callback, void *data);
	int (*Size)(int handle);
	int (*Flush)(int handle);
	bool (*Paging)(const char *name, corePagingInfo *info, int *handle);
};

// Our names. The second is for a stream that is written.
extern coreFileMethods *CurrentFileMethods;
extern coreFileMethods *CreateFileMethods;

int coreRawEnumFiles(const char *path, coreEnumFilesCallback callback, void *data);

#endif
