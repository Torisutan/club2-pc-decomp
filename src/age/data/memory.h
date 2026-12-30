// The file is memory.obj of the Midtown Madness 2 linker map, which has only variables there. The names are ours.
#ifndef DATA_MEMORY_H
#define DATA_MEMORY_H

// alignment is a power of 2. The start of the real block is stored in front of the result.
void *AllocateAligned(int size, int alignment, const char *file, int line);
void FreeAligned(void *block);

// Fills new memory with FillPattern, or gives each byte the low byte of its own address.
void FillMemory(void *block, int size);

extern void *(*AllocateHook)(int size, int alignment);
extern void (*FreeHook)(void *block);
extern unsigned int FillPattern;
extern bool FillWithAddress;

#endif
