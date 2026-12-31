// The file, class and method names are those of later versions of the engine, as far as we know them: not proven here.
#ifndef PH_CONFIG_H
#define PH_CONFIG_H

class phConfig {
public:
	static void EnableRefCounting();
	static bool IsRefCountingEnabled() { return RefCountingEnabled; }
	static bool IsDebugOn(int bit) { return (DebugFlags >> bit) & 1; }	// our name
	static void SetDebug(int bit, bool on)	// our name
	{
		if (on)
			DebugFlags |= 1 << bit;
		else
			DebugFlags &= ~(1 << bit);
	}

private:
	static unsigned int DebugFlags;
	static bool RefCountingEnabled;
};

#endif
