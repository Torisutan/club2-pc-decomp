// Names are ours, except the file name.
#ifndef MCRACEED_CARVIEWER_H
#define MCRACEED_CARVIEWER_H

#include "data/base.h"

class mcCarViewer : public datBase {
public:
	static void Create();
	static void Destroy();
	static mcCarViewer *Get();

	void Init();
	void Update();
	void Draw();
};

#endif
