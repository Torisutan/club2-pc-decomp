// The class name and Update are in the exe. Only what other files use is declared.
#ifndef MCUI_ASYNCIO_H
#define MCUI_ASYNCIO_H

#include "data/refcount.h"

// Loads the pictures and models of the menus while they are shown.
class mcUiAsyncIo : public datRefCount {
public:
	mcUiAsyncIo();                                       // 0x00456F40

	void Update();                                       // 0x00455EF0

private:
	char Unknown08[0xB0];
};

#endif
