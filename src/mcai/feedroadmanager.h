// The file name is FeedRoadManager.cpp, the class name follows it. The other names are ours. Only what other files use is declared.
#ifndef MCAI_FEEDROADMANAGER_H
#define MCAI_FEEDROADMANAGER_H

#include "data/base.h"
#include "vector/vector2.h"

class Matrix34;

// Where a player looks: people and cars come and go where that player does not see it.
class aiFeedView {
public:
	aiFeedView();                                        // 0x00503080

	virtual void Virtual00();
	virtual void Virtual04();
	virtual void Virtual08();
	virtual bool IsOutside(int zone, const Vector2 &position);	// +0x0C, a guess
	virtual void Virtual10();
	virtual bool Virtual14(int zone, const Vector2 &position);	// +0x14, if it is inside, a guess
	virtual void Virtual18();
	virtual bool IsVisible(const Vector2 &position);     // +0x1C, a guess

	void Set(const Matrix34 &matrix);                    // 0x005030E0

	Vector2 Position;                                    // +0x04
	char Unknown0C[0x20];
};

// Finds the roads around the players on which someone can appear.
class FeedRoadManager : public datBase {
public:
	FeedRoadManager(int kind);                           // 0x005018A0
	virtual ~FeedRoadManager();
	virtual void FindAll();                              // +0x04, those that the players see too, a guess
	virtual void Update();                               // +0x08

	bool IsPassDone();                                   // 0x005012E0, it has looked at all roads
	aiFeedView *GetView(int index);                      // 0x00501300
	void SetPlayer(int index, const Matrix34 &matrix);   // 0x00501330
	int GetRoad();                                       // 0x00501470, by chance, -1 without one
	bool HasRoads();                                     // 0x005014E0
	void NextPass();                                     // 0x005017A0
	void Reset();                                        // 0x005017C0

	char Unknown04[0x10];
	aiFeedView *Views;                                   // +0x14
	int NumPlayers;                                      // +0x18
	char Unknown1C[0x1C];
};

#endif
