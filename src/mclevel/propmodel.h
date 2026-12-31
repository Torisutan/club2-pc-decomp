// The file name is propmodel.cpp; the names are ours. Only what other files use is declared.
#ifndef MCLEVEL_PROPMODEL_H
#define MCLEVEL_PROPMODEL_H

#include "mclevel/cullable.h"

class Matrix34;

// The model of an object that stands in the city.
class mcPropModel : public mcCullable {
public:
	enum { FLAG_FLASHING = 1, FLAG_FAR = 2, FLAG_ANIM_TEXTURE = 4 };

	mcPropModel();
	virtual ~mcPropModel();

	void Init(const char *city, const char *name);       // 0x00521CE0
	void InitPart(const char *city, const char *name);   // 0x00521D10
	void SetMatrix(const Matrix34 *matrix, bool visibleFromFar);	// 0x00521D80, keeps the pointer
	void InitLights();                                   // 0x005212D0, a guess

	void SetFlag(int flag, bool on)
	{
		if (on)
			Flags |= flag;
		else
			Flags &= ~flag;
	}

	unsigned char Flags;                                 // +0x14
	char NumLights;                                      // +0x15
	short Unknown16;                                     // +0x16
	int Unknown18;                                       // +0x18, an array with a pointer for each light
	int Unknown1C;
	const Matrix34 *Matrix;                              // +0x20
};

#endif
