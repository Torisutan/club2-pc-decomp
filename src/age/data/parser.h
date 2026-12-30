#ifndef DATA_PARSER_H
#define DATA_PARSER_H

class datCallback;
struct datParserRecord {
	int Unknown;
};

class datParser {
public:
	void AddValue(const char *name, int *value, int count = 1) { AddRecord(5, name, value, count, 0); }
	void AddValue(const char *name, float *value, int count = 1) { AddRecord(6, name, value, count, 0); }

private:
	datParserRecord &AddRecord(int type, const char *name, void *data, unsigned short count, datCallback *callback);
};

#endif
