#ifndef DATA_RANDOM_H
#define DATA_RANDOM_H

// irand is a name from the Midtown Madness 2 linker map. RandSeed and the file name are ours.
extern unsigned int RandSeed;

// 0 to 32767
inline int irand()
{
	RandSeed = RandSeed * 214013 + 2531011;
	return (RandSeed >> 16) & 0x7fff;
}

#endif
