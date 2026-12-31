// The file name is popupmgr.c. The names are ours. Only what other files use is declared.
#ifndef MCHUD_POPUPMGR_H
#define MCHUD_POPUPMGR_H

#include "data/base.h"

class mcPopupMgr : public datBase {
public:
	static void Create(int count);
	static void Destroy();

	void Update();
	void Draw(bool);
};

extern mcPopupMgr *POPUPMGR;

#endif
