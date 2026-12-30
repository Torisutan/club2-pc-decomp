// Names: Stream in OpenMM2, code/midtown2/stream/stream.h (GPL-3.0), and the Midtown Madness 2 linker map.
// Only the functions that open a stream, and fgets. The rest of the file (0x00617AD0 to about 0x006181B0) is still open.
#include "data/stream.h"
#include "core/file.h"

// 0x00617C70
Stream *Stream::Open(const char *name, bool readOnly)
{
	const coreFileMethods *methods = readOnly ? CurrentFileMethods : CreateFileMethods;
	int handle = methods->Open(name, readOnly);
	if (handle < 0)
		return 0;
	if (OpenCallback && !OpenCallback(name, readOnly)) {
		methods->Close(handle);
		return 0;
	}
	return AllocStream(name, handle, methods);
}

// 0x00617CD0
Stream *Stream::Create(const char *name)
{
	int handle = CreateFileMethods->Create(name);
	if (handle >= 0)
		return AllocStream(name, handle, CreateFileMethods);
	return 0;
}

// 0x00617D00
Stream *Stream::Open(const char *name, const coreFileMethods *methods, bool readOnly)
{
	int handle = methods->Open(name, readOnly);
	if (handle < 0)
		return 0;
	if (OpenCallback && !OpenCallback(name, readOnly)) {
		methods->Close(handle);
		return 0;
	}
	return AllocStream(name, handle, methods);
}

// 0x00618100
int fgets(char *buffer, int size, Stream *stream)
{
	int length = 0;
	size--;
	while (size > 0) {
		int ch = stream->FastGetCh();
		if (ch == -1)
			break;
		*buffer++ = ch;
		size--;
		length++;
		if (ch == '\n')
			break;
	}
	*buffer = 0;
	return length;
}
