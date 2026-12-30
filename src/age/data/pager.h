#ifndef DATA_PAGER_H
#define DATA_PAGER_H

// What to call when a read is done. The names in this file are ours, except for datPager.
struct datPagerCallback {
	void (*Function)(void *data, int parameter);
};

// A page file, which is read in pages of 2 KB while the game runs.
class datPager {
public:
	enum { PageShift = 11 };

	int Unknown00;                                       // +0x00
	int PageCount;                                       // +0x04
};

// Schedules a read of whole pages. False if that is not possible.
bool FUN_006166b0(void *dest, datPager *pager, int firstPage, int pageCount, const datPagerCallback *callback, int parameter);

#endif
