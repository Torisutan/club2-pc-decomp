// The names are ours. The code is at 0x00515970 to 0x00516600, partly in mctriggerarrayfactory.cpp.
#ifndef MCGAME_TRIGGER_H
#define MCGAME_TRIGGER_H

#include "atl/array.h"

class datBaseTokenizer;
class mcRacer;
class mcTriggerEvent;

// A place where something happens as soon as a racer gets there. What happens is a list of events.
class mcTrigger {
public:
	enum { STATE_WAITING, STATE_ACTIVE, STATE_DONE };

	virtual ~mcTrigger();                                // 0x00516430
	virtual void Init();                                 // 0x00516120
	virtual void Shutdown();                             // 0x00516150
	virtual void Draw() = 0;                             // 0x00516480
	virtual bool Test(mcRacer *racer) = 0;               // 0x005164A0, starts the trigger if the racer is there
	virtual bool OpponentLapDone(int opponent, int lapsLeft);	// 0x005160F0
	virtual void Restart(int opponent);                  // 0x005163E0
	virtual bool IsForLap(int opponent, int lapsLeft);   // 0x005163B0
	virtual bool Update();                               // 0x005161B0
	virtual void Start(int kind);                        // 0x00516250
	virtual bool Load(int count, datBaseTokenizer &tokenizer);	// 0x00515FF0
	virtual void Reset();                                // 0x005162A0
	virtual void SetNumAmbients(int count);              // 0x005162D0
	virtual void SetDone() { State = STATE_DONE; }       // 0x00515970
	virtual void SetWaiting() { State = STATE_WAITING; }	// 0x00515980
	virtual void LoadEvents(int count, datBaseTokenizer &tokenizer);	// 0x005160D0
	virtual bool LoadPlace(datBaseTokenizer &tokenizer);	// 0x00516450
	virtual bool LoadTriggerBy(datBaseTokenizer &tokenizer);	// 0x00516020

	atArray<mcTriggerEvent *> Events;                    // +0x04
	int State;                                           // +0x0C
	bool Repeat;                                         // +0x10
	bool PlayerTriggered;                                // +0x11, a player can set it off
	int OpponentTriggered;                               // +0x14, the opponent that can set it off, -1 for each
	int ResetProp;                                       // +0x18, in what lap it can be set off again
};

#endif
