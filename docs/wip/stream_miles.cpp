// A function of src/age/agesnd/stream_miles.cpp. Paste it there to compile it; the datPager callback and the tables are in that file.
// ReadNext: the same code, but retail keeps the offset in ebp and the page in eax, ours in eax and ecx (also with other forms of page and ReadSkip, 6 variants).
#include "agesnd/stream_miles.h"

// Round 7 (7 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005DB0F0
void milesStream::ReadNext(bool first)
{
	int offset = Offset;
	int page = (offset >> datPager::PageShift) + (first ? 0 : 1);
	int pageCount = first ? sizeof(ReadBuffer) >> datPager::PageShift : ChunkSize >> datPager::PageShift;

	if (LastRead && Status == STREAM_PLAYING_LOOPED)
		ReadSkip = offset - (offset & ~(HeaderSize - 1));
	else
		ReadSkip = 0;
	if (page + pageCount >= Pager.PageCount) {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, Pager.PageCount - page, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = Size - Offset;
		LastRead = true;
	}
	else {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, pageCount, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = pageCount << datPager::PageShift;
		LastRead = false;
	}
	ReadCount -= ReadSkip;
	Offset += ReadCount;
	if (first)
		Offset -= HeaderSize;
	if (Offset == Size)
		Offset = LoopStart;
}
