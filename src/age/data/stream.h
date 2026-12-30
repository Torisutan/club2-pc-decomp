#ifndef DATA_STREAM_H
#define DATA_STREAM_H

struct coreFileMethods;

// Member names: Stream in OpenMM2, code/midtown2/stream/stream.h (GPL-3.0). The inline functions have our names.
class Stream {
public:
	static Stream *Open(const char *name, bool readOnly);
	static Stream *Open(const char *name, const coreFileMethods *methods, bool readOnly);
	static Stream *Create(const char *name);
	static void SetOpenCallback(bool (*callback)(const char *name, bool readOnly));	// our name
	int Read(void *data, int size);
	int Write(const void *data, int size);
	int GetCh();
	int PutCh(unsigned char ch);
	int ReadByte(void *data, int count) { return Read(data, count); }
	int ReadShort(void *data, int count) { return Read(data, count << 1) >> 1; }
	int ReadInt(void *data, int count) { return Read(data, count << 2) >> 2; }
	int ReadFloat(void *data, int count) { return Read(data, count << 2) >> 2; }
	int FastGetCh() { return CurrentBufferOffset < CurrentBufferSize ? (unsigned char)Buffer[CurrentBufferOffset++] : GetCh(); }
	int FastPutCh(char ch)
	{
		if (!CurrentBufferSize && CurrentBufferOffset < BufferSize)
			return Buffer[CurrentBufferOffset++] = ch;
		return PutCh(ch);
	}
	int Seek(int offset);
	int Close();
	int Size();

	static bool (*OpenCallback)(const char *name, bool readOnly);	// our name

private:
	static Stream *AllocStream(const char *name, int handle, const coreFileMethods *methods);

	const coreFileMethods *Methods;      // +0x00
	int Handle;                          // +0x04
	char *Buffer;                        // +0x08
	int CurrentFileOffset;               // +0x0C
	int CurrentBufferOffset;             // +0x10
	int CurrentBufferSize;               // +0x14, bytes read ahead, 0 when writing
	int BufferSize;                      // +0x18
};

void fprintf(Stream *stream, const char *format, ...);
int fgets(char *buffer, int size, Stream *stream);

#endif
