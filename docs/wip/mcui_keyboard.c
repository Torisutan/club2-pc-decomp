// Not exact. The rest of the file is in src/mcui/keyboard.c.
#include <new>
#include "mcui/keyboard.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/string.h"
#include "data/timemgr.h"
#include "gfx/texture.h"
#include "input/keyboard.h"
#include "mcgame/mcdata.h"
#include "mcgame/options.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "ui/input.h"
#include "ui/master.h"
#include "ui/string.h"

#include <string.h>

// One instruction differs, and only in its encoding: the store to SavedTextKeys in the loop has i as the base and this as the index, the
// exe has it the other way round.
// 0x0044E7D0
void mcUiKeyboard::Create(int rows, int columns, int size, const char *text, int keys)
{
	MaxLength = size - 1;
#line 167
	Text = NEW char[size];
	SetText(text);
	Rows = rows;
	Columns = columns;
	int index = 0;
	int i;
	if (keys & KEYS_DIGITS) {
		for (; index < 10; index++) {
			char digit[8];
			formatf(digit, sizeof(digit), "%d", index);
			Keys[index] = MakeKey(digit, digit, 1, 1, mcUiKey::Character);
		}
		index += Columns - 10;
	} else if (keys & KEYS_DIGITS_WITH_SIGNS) {
		for (i = 0; i < 10; i++) {
			switch (i) {
			case 0: Keys[index] = MakeKey("0", "!", 1, 1, mcUiKey::Character); break;
			case 1: Keys[index] = MakeKey("1", "?", 1, 1, mcUiKey::Character); break;
			case 2: Keys[index] = MakeKey("2", ",", 1, 1, mcUiKey::Character); break;
			case 3: Keys[index] = MakeKey("3", ".", 1, 1, mcUiKey::Character); break;
			case 4: Keys[index] = MakeKey("4", ";", 1, 1, mcUiKey::Character); break;
			case 5: Keys[index] = MakeKey("5", ":", 1, 1, mcUiKey::Character); break;
			case 6: Keys[index] = MakeKey("6", "-", 1, 1, mcUiKey::Character); break;
			case 7: Keys[index] = MakeKey("7", "(", 1, 1, mcUiKey::Character); break;
			case 8: Keys[index] = MakeKey("8", ")", 1, 1, mcUiKey::Character); break;
			case 9: Keys[index] = MakeKey("9", "=", 1, 1, mcUiKey::Character); break;
			}
			index++;
		}
		index += Columns - 10;
	}
	int count = 0;
	if (keys & KEYS_LETTERS) {
		char letter = 'A';
		for (i = 0; i < 26; i++) {
			char lower[8];
			char upper[8];
			formatf(lower, sizeof(lower), "%c", (char)(letter + ('a' - 'A')));
			formatf(upper, sizeof(upper), "%c", letter);
			Keys[index++] = MakeKey(lower, upper, 1, 1, mcUiKey::Character);
			letter++;
		}
		Keys[index] = MakeKey("KB_Shift", "KB_Shift", 1, 4, mcUiKey::Shift);
		for (i = 1; i < Keys[index]->Columns; i++)
			Keys[index + i] = Keys[index];
		index += i;
		count += 30;
	}
	if (keys & KEYS_8) {
		Keys[index++] = MakeKey("?", "?", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("!", "!", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(".", ".", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(",", ",", 1, 1, mcUiKey::Character);
		count += 4;
	}
	if (keys & KEYS_10) {
		Keys[index++] = MakeKey(";", ";", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(":", ":", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("\\", "\\", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey(")", ")", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("(", "(", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("=", "=", 1, 1, mcUiKey::Character);
		count += 6;
	}
	if (keys & KEYS_80) {
		Keys[index++] = MakeKey("-", "-", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("*", "*", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("+", "+", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("/", "/", 1, 1, mcUiKey::Character);
		count += 4;
	}
	if (keys & KEYS_20) {
		Keys[index++] = MakeKey(">", ">", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("<", "<", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("\"", "\"", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("'", "'", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("@", "@", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("#", "#", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("$", "$", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("%", "%", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("&", "&", 1, 1, mcUiKey::Character);
		Keys[index++] = MakeKey("_", "_", 1, 1, mcUiKey::Character);
		count += 10;
	}
	// The wide keys start a new row.
	int rest = count % Columns;
	if (rest)
		index += Columns - rest;
	Keys[index] = MakeKey("KB_Backspace", "KB_Backspace", 1, 3, mcUiKey::Backspace);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	BackspaceKey = index;
	index += i;
	Keys[index] = MakeKey("KB_Accept", "KB_Accept", 1, 4, mcUiKey::Accept);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	AcceptKey = index;
	index += i;
	Keys[index] = MakeKey("KB_Space", "KB_Space", 1, 3, mcUiKey::Space);
	for (i = 1; i < Keys[index]->Columns; i++)
		Keys[index + i] = Keys[index];
	SpaceKey = index;
	index += i;
	Rows = index / Columns;
	if (index % Columns)
		Rows++;
	if (keys & KEYS_SAVED_TEXTS) {
		for (i = 0; i < Rows - 1; i++) {
			Keys[index] = MakeKey("KB_Empty", "KB_Empty", 1, columns, mcUiKey::SavedText);
			SavedTextKeys[i] = index;
			index++;
		}
		Keys[index] = MakeKey("Back", "Back", 1, columns / 2, mcUiKey::Back);
		SavedTextKeys[i] = index;
		index++;
		Keys[index] = MakeKey("KB_Set", "KB_Set", 1, columns / 2, mcUiKey::SetText);
		SetTextKey = index;
		SavedTextKeys[i + 1] = index;
	}
	Created = true;
}

// 13 instructions differ. The exe loads forward once, before it tests vertical, and its first loop ends with a jump out of the loop and one back; here
// each branch loads forward, and the loop ends with a jump back. Goes on to the next key that can be pressed now. Round 7: 2 variants without effect.
// Later 20 more: endless loops with break or continue, step before the if, in the call, with if and else; none puts the load before the test.
// 0x0044EF50
void mcUiKeyboard::MoveCursor(bool vertical, bool forward)
{
	if (vertical) {
		int step = forward ? 1 : -1;
		int column, row;
		do {
			MoveRow(step);
			column = Column;
			row = Row;
		} while (GetKey(row, column) == Keys[CurrentKey] || IsTextEmpty() && GetKey(row, column)->Action == mcUiKey::Accept ||
			!GetKey(row, column) || GetKey(row, column)->Action == mcUiKey::SavedText && !InSavedTexts ||
			GetKey(row, column)->Action == mcUiKey::Back && !InSavedTexts);
	} else {
		int step = forward ? 1 : -1;
		int column, row;
		do {
			MoveColumn(step);
			column = Column;
			row = Row;
		} while (GetKey(row, column) == Keys[CurrentKey] || IsTextEmpty() && GetKey(row, column)->Action == mcUiKey::Accept ||
			!GetKey(row, column) || GetKey(row, column)->Action == mcUiKey::SavedText && !InSavedTexts ||
			GetKey(row, column)->Action == mcUiKey::Back && !InSavedTexts);
	}
	CurrentKey = Columns * Row + Column;
	if (GAMESTATE->State != mcGameStateBase::STATE_FRONTEND && GAMESTATE->State != mcGameStateBase::STATE_RACE_EDITOR)
		Sound->SetSound("HUD:locked");
	else
		Sound->SetSound("ui:locked");
	Sound->Play();
}
