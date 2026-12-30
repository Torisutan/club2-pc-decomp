#ifndef CORE_OUTPUT_H
#define CORE_OUTPUT_H

void Printf(const char *format, ...);
void Messagef(const char *format, ...);
void Displayf(const char *format, ...);
void Warningf(const char *format, ...);
void Errorf(const char *format, ...);
void Quitf(const char *format, ...);

char *formatf(char *buffer, int size, const char *format, ...);

class datOutput {
public:
	static bool OutputSent;
};

#endif
