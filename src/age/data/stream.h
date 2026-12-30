#ifndef DATA_STREAM_H
#define DATA_STREAM_H

class Stream {
public:
	int Read(void *data, int size);
	int Close();
};

#endif
