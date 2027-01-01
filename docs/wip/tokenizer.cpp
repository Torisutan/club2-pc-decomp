// Not exact yet. Belongs in src/age/data/tokenizer.cpp, between CheckIToken and SkipToEndOfLine.

// Same code up to the last loop. Retail loads `buffer` into edx once, before that loop, and uses it for the final 0 too; ours loads it
// inside the loop and again at the end.
// Round 7 (7 variants): Tried: while in place of for, a break, a copy of buffer, a test of length around the loop.
// 0x00615640
int datBaseTokenizer::GetTokenToChar(char *buffer, int size, char end)
{
	int length = 0;
	bool leading = true;
	while (length < size) {
		int ch = GetTokenCh();
		if (ch == CommentChar)
			SkipComment();
		if (ch == -1) {
			if (!length)
				length = -1;
			break;
		}
		if (ch == end)
			break;
		if (leading && IsSpace(ch))
			continue;
		leading = false;
		buffer[length++] = ch;
	}
	for (int i = length - 1; i >= 0 && IsSpace(buffer[i]); i--)
		length--;
	if (length >= 0)
		buffer[length] = 0;
	return length;
}
