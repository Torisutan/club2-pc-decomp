// The file name is carmodel.c. The names are ours. Only what other files use is declared.
#ifndef MCGAME_CARMODEL_H
#define MCGAME_CARMODEL_H

#include <wchar.h>
#include "mclevel/cullable.h"
#include "vector/matrix34.h"
#include "vehicle/model.h"

class gfxTexture;
class mcCarShadow;
class mcSpotlightBeam;
class vehCarSim;
class vehDriver;

// What all cars with the same model share (carmodeltype.c).
class mcCarModelType {
public:
	char Unknown0000[0x3784];
	gfxTexture *ReflectionTexture;                       // +0x3784
	int Unknown3788[0x6D];
	int NumPaints;                                       // +0x393C, a guess
};

class mcCarModel : public vehModel, public mcCullable {
public:
	enum { MaxHeadlights = 2 };

	mcCarModel();

	virtual void Reset();
	virtual void Update();

	void Init(const char *name, const Matrix34 &matrix, vehCarSim *carSim, bool damage, bool highLods, bool bike);	// 0x004CDCB0
	void ResetDamage();                                  // 0x004C4B90
	void SetHeadlights(bool on);                         // 0x004C4BF0
	void FUN_004c5030(int color, int, const wchar_t *name, bool, bool, bool always);	// draws the name of the driver above the car

	void SetLights(int lights, bool on);                 // 0x004C4BC0, a bit for each
	bool IsLightOn(int light) const { return LightFlags >> light & 1; }
	mcSpotlightBeam *GetHeadlight(int index) const { return Headlights[index]; }
	mcCarModelType *GetType() const { return (mcCarModelType *)Type; }

	bool Unknown20;                                      // +0x20
	int Unknown24[16];
	int Paint;                                           // +0x64
	int Unknown68;
	vehDriver *Driver;                                   // +0x6C
	int Unknown70[0x255A];
	mcSpotlightBeam *Headlights[MaxHeadlights];          // +0x95D8
	mcCarShadow *Shadow;                                 // +0x95E0
	int Unknown95E4;
	unsigned short LightFlags;                           // +0x95E8, a bit for each light that is on
	int Unknown95EC;
	Matrix34 Unknown95F0;                                // +0x95F0, which side of it is up matters to the rain
	int Unknown9620[15];
	bool Unknown965C;                                    // +0x965C, the maps show the car only if it is set
	int Unknown9660[0x2C0];
	bool UnknownA160;
	bool UnknownA161;                                    // +0xA161, the car does not touch the others, a guess
	char UnknownA162[2];
	bool UnknownA164;                                    // +0xA164, the lights of a cop's icon can be on
	int UnknownA168[4];
	short VisibleInOwnView;                              // +0xA178, from a message of the exe: "IsVisibileInOwnView"
	int UnknownA17C[7];
};

void LoadCarModelIcons();
void FreeCarModelIcons();

#endif
