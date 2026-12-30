#ifndef DATA_MEMSTREAM_H
#define DATA_MEMSTREAM_H

// A stream over a block of memory. Names: Midtown Madness 2 linker map (memstream.obj).
class datMemStream {
public:
	int Read(void *data, int size);
	int Write(const void *data, int size);
	int GetCh();
	int PutCh(unsigned char ch);
	int Close();
	int Size();
	int Capacity();                                      // our name
};

#endif
