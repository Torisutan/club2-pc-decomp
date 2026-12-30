#include <stdarg.h>

extern unsigned int sOutputMask;
extern void (*sDefaultPrinter)(int level, const char *format, va_list args);

// 0x00618640
void Printf(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(0, format, args);
	}
}

// 0x00618660
void Messagef(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(1, format, args);
	}
}

// 0x00618680
void Displayf(const char *format, ...)
{
	if (sOutputMask & 2) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(2, format, args);
	}
}

// 0x006186A0
void Warningf(const char *format, ...)
{
	if (sOutputMask & 4) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(3, format, args);
	}
}

// 0x006186C0
void Errorf(const char *format, ...)
{
	if (sOutputMask & 8) {
		va_list args;
		va_start(args, format);
		sDefaultPrinter(4, format, args);
	}
}
