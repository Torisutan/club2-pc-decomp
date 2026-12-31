#ifndef PH_SURFACE_H
#define PH_SURFACE_H

#include "ph/materialmgr.h"

// The materials of the level are all lvlMaterials.
class lvlMaterialMgr : public phMaterialMgr {
public:
	lvlMaterialMgr(int maxMaterials);
	virtual ~lvlMaterialMgr();
	virtual phMaterial *Load(datBaseTokenizer &tokenizer);
	virtual phMaterial *Load(Stream *stream);
	virtual void Place(datResource &resource);

	lvlMaterial *Find(const char *name) const;

	static phMaterialMgr *CreateInstance(int maxMaterials);
	static void DeleteInstance();

	static lvlMaterial *Default;         // our name
};

#endif
