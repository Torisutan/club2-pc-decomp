// Not exact: one function of src/mcaudio/mcmusic.c.
#include "mcaudio/mcmusic.h"

#include <string.h>

// Same code, other block order: retail has the shared `return false` right after the first test, ours at the end.
// Another 5 (||, nested, else if): always this block order.
// 0x0052E6D0
bool mcMP3Playlist::GetTitle(int index, wchar_t *title, int size)
{
	if (index < 0)
		return false;
	if (index >= Count)
		return false;
	if (index >= Titles.GetCount())
		return false;
	int length = Titles[index].GetLength();
	if (length >= size)
		length = size - 1;
	memcpy(title, (const wchar_t *)Titles[index], length * sizeof(wchar_t));
	title[length] = 0;
	return true;
}
