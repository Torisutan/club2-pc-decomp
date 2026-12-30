#ifndef DATA_TIMER_H
#define DATA_TIMER_H

class Timer {
public:
	Timer();
	void Reset() { StartTime = Ticks(); }
	float Time() const { return (Ticks() - StartTime) * TicksToSeconds; }

	static unsigned int QuickTicks();
	static unsigned int Ticks();
	static void Sleep(int milliseconds);

	static float TicksToSeconds;

private:
	unsigned int StartTime;
};

#endif
