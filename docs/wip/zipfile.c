// Not exact yet. Belongs in src/age/zipfile/zipfile.c, before PackNames.
#include "core/output.h"

// Returns the packed size. dest can be 0.
// Same instructions, other registers: retail keeps name in ebp and size in edi, and reads dest from the stack each time.
// Ours keeps dest in edi and size in ebp, and writes name back to the stack. Closest so far: a separate variable for the
// character, and `if (dest) dest[size++] = buffer; else size++;` only at the end (then `add eax, -44` instead of `sub eax, 44`).
// Round 8 (7 variants): an inline for the write, size by reference, the loop with break, a variable for the character: dest stays in the register.
// Round 11 (3 variants, limit): the code table in an inline function (too large, gets called), while in place of do: the same 80 lines.
// 0x005FCA60
int PackName(char *dest, const char *name)
{
	int bits = 0;
	int buffer = 0;
	int size = 0;
	int code;
	do {
		code = (unsigned char)*name++;
		if (code >= 'A' && code <= 'Z')
			code = code - 'A' + 21;
		else if (code >= 'a' && code <= 'z')
			code = code - 'a' + 21;
		else if (code >= '0' && code <= '9')
			code = code - '0' + 10;
		else {
			switch (code) {
			case 0: break;
			case ' ': code = 1; break;
			case '#': code = 2; break;
			case '$': code = 3; break;
			case '(': code = 4; break;
			case ')': code = 5; break;
			case '-': code = 6; break;
			case '.': code = 7; break;
			case '/':
			case '\\': code = 8; break;
			case '_': code = 20; break;
			case '~': code = 47; break;
			default:
				if (code >= 128 && code < 192) {
					code -= 128;
				} else {
					Warningf("Character %c (%d) in zipfile name", code, code);
					code = 48;	// a 0 in CodeToChar, but not the end of the name
				}
			}
		}
		buffer |= code << bits;
		bits += 6;
		if (bits >= 8) {
			if (dest)
				dest[size] = buffer;
			size++;
			buffer >>= 8;
			bits -= 8;
		}
	} while (code);
	if (bits) {
		if (dest)
			dest[size] = buffer;
		size++;
	}
	return size;
}
