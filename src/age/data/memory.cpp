#include "data/memory.h"
#include "core/new.h"

unsigned int FillPattern = 0xCDCDCDCD;
void (*FreeHook)(void *block);
void *(*AllocateHook)(int size, int alignment);
bool FillWithAddress;

// 0x00613ED0
void *AllocateAligned(int size, int alignment, const char *file, int line)
{
	if (AllocateHook)
		return AllocateHook(size, alignment);
	char *block = (char *)operator new(size + alignment, file, line);
	void **aligned = (void **)((int)(block + alignment) & ~(alignment - 1));
	aligned[-1] = block;
	return aligned;
}

// 0x00613F20
void FreeAligned(void *block)
{
	if (!FreeHook && block)
		operator delete(((void **)block)[-1]);
}

// 0x00613F40
void FillMemory(void *block, int size)
{
	if (FillWithAddress) {
		unsigned char *bytes = (unsigned char *)block;
		while (size--) {
			*bytes = (int)bytes;
			bytes++;
		}
		return;
	}

	unsigned int pattern = FillPattern;
	unsigned int *words = (unsigned int *)block;
	while (size > 3) {
		*words++ = pattern;
		size -= 4;
	}
	unsigned char *bytes = (unsigned char *)words;
	while (size) {
		*bytes++ = pattern;
		pattern >>= 8;
		size--;
	}
}
