// The file name is ambientvehicle.cpp. The names are ours. Only what other files use is declared.
#ifndef MCAI_AMBIENTVEHICLE_H
#define MCAI_AMBIENTVEHICLE_H

#include "atl/array.h"
#include "mcai/railnetwork.h"
#include "mclevel/cullable.h"
#include "ph/collider.h"
#include "ph/inst.h"
#include "vector/matrix34.h"

class aiAmbientVehicle;
class aiRaceVehicle;
class mcPlayer;
class phImpact;
class phLevel;

// The trailer of a truck.
struct aiAmbientTrailer {
	int Unknown000[90];
	Matrix34 Matrix;                                     // +0x168
};

// What makes a vehicle move like an object.
class aiAmbientCollider : public phCollider {
public:
	char Unknown078[0xCC];
	phInertialCS OwnInertialCS;                          // +0x144
};

// Vehicles of a kind that do not drive now.
class aiAmbientVehicleList {
public:
	void Add(aiAmbientVehicle *vehicle);                 // 0x004EFC10
	void Remove(aiAmbientVehicle *vehicle);              // 0x004EFBC0
	aiAmbientVehicle *Find(aiAmbientVehicle *vehicle);   // 0x004E64B0

	aiAmbientVehicle *GetLast() { return Vehicles.GetCount() > 0 ? Vehicles.Last() : 0; }

	atArray<aiAmbientVehicle *> Vehicles;
};

// What all vehicles of a kind have in common.
class aiAmbientVehicleType {
public:
	enum { LIST_TRAFFIC, LIST_RACE, NumLists };

	aiAmbientVehicleType();                              // 0x004F4F90
	virtual ~aiAmbientVehicleType();                     // 0x004F4F20

	void Load(short count);                              // 0x004F4390
	void Unload();                                       // 0x004F4190
	bool IsLoaded() const { return Loaded; }
	void Release() { if (IsLoaded()) Unload(); }

	int Unknown004[20];
	aiAmbientVehicleList Lists[NumLists];                // +0x054
	bool Loaded;                                         // +0x064
	int Unknown068;
	char Name[0x15C];                                    // +0x06C, the size is not known
	Vector2 HalfSize;                                    // +0x1C8, a guess
	int Unknown1D0;
	float Radius;                                        // +0x1D4, a guess
	int Unknown1D8[8];
	int Unknown1F8;
	int Unknown1FC[67];
	Vector3 TrailerMin;                                  // +0x308, a guess
	Vector3 TrailerMax;                                  // +0x314
	int Unknown320[208];
};

// A car of the traffic.
class aiAmbientVehicle : public aiObstacle, public mcCullable, public phInstBreakable {
public:
	enum { OBSTACLE_TYPE = 2 };                          // what Virtual14 returns

	aiAmbientVehicle();                                  // 0x004EFC50
	virtual ~aiAmbientVehicle();                         // 0x004F1910

	virtual const Matrix34 &GetObstacleMatrix();
	virtual const Vector3 &GetVelocity();
	virtual float GetSize(Vector2 &size);
	virtual int Virtual14();
	virtual void Draw(int pass);

	bool Activate(unsigned short rail, float position, int variant);	// 0x004F0FE0
	void Deactivate();                                   // 0x004F1170
	bool AcquireCollider();                              // 0x004F1770, false if there is none left
	void SetRail(int rail, float position);              // 0x004EFAA0, for a change of lanes
	void ForgetPlayer(mcPlayer *player);                 // 0x004ED790
	int GetIndex();                                      // 0x004EEAF0

	aiRaceVehicle *RaceVehicle;                          // +0x074
	bool Unknown078;
	bool Unknown079;
	bool Unknown07A;
	char Side;                                           // +0x07B, 1 or -1 to make way for a player, a guess
	mcPlayer *Player;                                    // +0x07C
	int Unknown080[2];
	float Skill;                                         // +0x088, 0 to 1 by chance, a guess
	int Unknown08C[12];
	int List;                                            // +0x0BC, of the type
	int Unknown0C0[13];
	Vector3 Position;                                    // +0x0F4
	Vector3 Direction;                                   // +0x100, a guess
	float Speed;                                         // +0x10C
	int Unknown110[3];
	aiAmbientTrailer *Trailer;                           // +0x11C
	float RailPart;                                      // +0x120, how far it is on the rail, 0 to 1
	float InvRailLength;                                 // +0x124
	float Unknown128;
	aiRail *Rail;                                        // +0x12C
	aiRail *NextRail;                                    // +0x130
	int Unknown134[16];
	aiAmbientVehicleType *Type;                          // +0x174
	aiAmbientCollider *Collider;                                // +0x178
	int Unknown17C[2];
	char Unknown184[3];
	char LaneChange;                                     // +0x187, 2 while it changes lanes
	int Unknown188[11];
};

#endif
