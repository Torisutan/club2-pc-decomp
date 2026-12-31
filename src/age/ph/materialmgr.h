#ifndef PH_MATERIALMGR_H
#define PH_MATERIALMGR_H

#include "ph/material.h"

class HashTable;

// Every material of the game by name. For the names see material.h.
class phMaterialMgr {
public:
	phMaterialMgr(phMaterial *defaultMaterial, int maxMaterials);
	virtual ~phMaterialMgr();
	virtual phMaterial *Load(datBaseTokenizer &tokenizer);
	virtual phMaterial *Load(Stream *stream);
	virtual void Place(datResource &resource);	// our name

	phMaterial *Find(const char *name) const;
	void AddToTable(phMaterial *material);

	static phMaterialMgr *CreateInstance(phMaterial *defaultMaterial, int maxMaterials);
	static phMaterialMgr *GetInstance() { return Instance ? Instance : CreateInstance(0, 100); }

	static phMaterial *Default;          // our name
	static phMaterialMgr *Instance;

protected:
	static int NumInstances;             // our name
	static HashTable Table;              // our name

	phMaterial **Materials;              // +0x04
	int Unknown08;                       // +0x08
	int NumMaterials;                    // +0x0C
	int MaxMaterials;                    // +0x10
	char (*Names)[32];                   // +0x14
};

#endif
