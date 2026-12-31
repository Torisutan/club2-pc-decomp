// The file name is copheli.cpp. The names are ours. Only what other files use is declared.
#ifndef MCAI_COPHELI_H
#define MCAI_COPHELI_H

class datBaseTokenizer;

// A helicopter of the police.
class aiCopHelicopter {
public:
	aiCopHelicopter();                                   // 0x004AF010
	~aiCopHelicopter();                                  // 0x004AE950

	void Load(datBaseTokenizer &tokenizer);              // 0x004AE8E0

	char Unknown00[0xD4];
};

#endif
