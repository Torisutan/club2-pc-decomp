// The names are ours. The code is at 0x005152E0 to 0x00515960, its file is not known. Only what other files use is declared.
#ifndef MCGAME_TRIGGERMGR_H
#define MCGAME_TRIGGERMGR_H

class datBaseTokenizer;

// The triggers of a race: places where something happens as soon as a racer gets there, or after some time.
class mcTriggerMgr {
public:
	mcTriggerMgr();                                      // 0x005155F0
	virtual ~mcTriggerMgr();                             // 0x00515750

	virtual void Init();
	virtual void Shutdown();
	virtual void Reset();
	virtual void Load(datBaseTokenizer &tokenizer);
	virtual void LoadTimers(datBaseTokenizer &tokenizer);
	virtual void Update();
	virtual void Draw();

	void FUN_00515430();
	void FUN_005155c0(int player);                       // when a car is put back on the road
	void OpponentLapDone(int opponent, int lapsLeft);    // 0x00515730
	void SetNumAmbients(int count);                      // 0x00515700, more vehicles that can set off a trigger, a guess

	bool Enabled;                                        // +0x04
	int Unknown08[7];
};

#endif
