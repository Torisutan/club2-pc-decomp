// Not exact, 8 instructions differ. For Cells the exe multiplies by the parameter columnCount, which it keeps in a register for the
// allocation of Columns, but if the code does so here other registers change (56 instructions). The rest of the file is in src/mcui/listmenu.c.
// The file name is in the exe, next to the allocations. The names of the methods are ours.
#include "mcui/listmenu.h"
#include "mcui/mouse.h"
#include "core/new.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/texture.h"
#include "gfx/viewport.h"
#include "input/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "snd_control/control.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "ui/master.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <wchar.h>

// #line gives an allocation its original line number, which the exe holds.

// 8 lines differ: for the size of Cells the exe loads MaxItems, then columnCount (the argument) into edi, and multiplies both registers; here it is
// listCount * ColumnCount (the member) * MaxItems. The argument there moves listCount from ebp to edi from the top on (54 lines). About 17 variants.
// 0x00462430
mcUiListMenu::mcUiListMenu(const char *name, int columnCount, int maxItems, int priority, bool buffered, const char *font, bool wordWrap)
	: uiVisual(name, 0, 0, 0), Buffered(buffered), MaxItems(maxItems), ColumnCount(columnCount), Columns(0), Items(0), Cells(0),
	BoundingBoxHeight(250), RowHeight(20), HasTexts(false), Font(0), TextZoom(1.0f), NextList(0), CurrentList(0), LastList(0),
	Changed(false), CursorChanged(false), CursorPulseSpeed(2.75f), CursorMinPulseValue(0.7f), CrossFadeStart(0.0f), CrossFading(false),
	CrossFadeAnimLength(0.5f), Animation(NoAnimation), AnimationStart(0.0f), AnimationLength(0.0f), WordWrap(wordWrap),
	UpDownAnimLengthMin(0.13f), UpDownAnimLengthMax(0.25f), NumLinesToMaxUpDownSpeed(4), SlideInAnimLength(1.3f),
	SlideInInitialPauseLength(0.5f), SlideInOffScreenPos(700), SlideOutAnimLength(0.7f), SlideOutOffScreenPos(-700), DownWanted(false),
	UpWanted(false), LinesToGo(0), UpSound(0), DownSound(0), SlideInSound(0), SlideOutSound(0), SlideInSoundPlayed(true),
	SlideOutSoundPlayed(true), MouseRow(-1), RepeatCount(0), Hiding(true)
{
	int listCount = buffered == true ? ListCount : 1;
	AddToMaster(priority);
	SetTuned(true);
	for (int i = 0; i < ListCount; i++) {
		Counts[i] = 0;
		Scroll[i] = 0.0f;
	}
#line 52
	Items = NEW Item[MaxItems * listCount];
	Cells = NEW Cell[MaxItems * listCount * ColumnCount];
	Columns = NEW mcUiListColumn[columnCount];
#line 56
	ItemData = NEW uiItemEventData;
	Font = txtGetFontTex(font, false);
	Font->SetHalfPixel(true);
	Colors[ColorRegular].Set(0.0f, 0.6f, 0.6f, 1.0f);
	Colors[ColorCursor].Set(0.8f, 0.8f, 0.8f, 1.0f);
	Colors[ColorMultiplier].Set(1.0f, 1.0f, 1.0f, 1.0f);
	if (Buffered) {
		NextList = 0;
		CurrentList = 1;
		LastList = 2;
	} else {
		NextList = CurrentList = LastList = 0;
	}
}

// Was in src/ behind a comment that hid it from match.py: not exact.
// Draws two lists, one fading into the other. They are the same one if the menu is not buffered.
// 0x00461A20
void mcUiListMenu::DrawLists(int list, int lastList, int cursorRow, int cursorRowInLast, float alpha, float fade, int x, int y,
	int rowHeight, float progress, float pulse, int lastCursorRow, int lastCursorRowInLast)
{
	txtFormat format;
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	gfxViewport::Window window = viewport->CurrentWindow;
	Vector4 lastColor(0.0f, 0.0f, 0.0f, 0.0f);
	if (WordWrap)
		format.Flags |= txtFormat::WORD_WRAP;
	else
		format.Flags &= ~txtFormat::WORD_WRAP;
	format.Top = 0;
	format.Left = 0;
	format.Bottom = 100;
	int top, first, last;
	GetVisibleRows(list, cursorRow, y, top, first, last);
	int lastTop, lastFirst, lastLast;
	GetVisibleRows(lastList, cursorRowInLast, y, lastTop, lastFirst, lastLast);
	Vector4 textureColor = Colors[ColorMultiplier];
	textureColor.w *= alpha;
	int count = Max(last - first, lastLast - lastFirst) + 1;
	int height = BoundingBoxHeight;
	if (y + height > gfxPipeline::m_iHeight)
		height = gfxPipeline::m_iHeight - y;
	viewport->SetWindow(0, y, gfxPipeline::m_iWidth, height, window.Near, window.Far);
	int left = x;
	for (int column = 0; column < ColumnCount; column++) {
		int row = first;
		int rowY = top;
		if (Columns[column].HasText) {
			format.Right = Columns[column].Width - 1;
			switch (Columns[column].AlignmentH) {
			case mcUiListColumn::AlignCenter:
				format.Flags = format.Flags & ~(txtFormat::LEFT | txtFormat::RIGHT) | txtFormat::CENTER;
				break;
			case mcUiListColumn::AlignLeft:
				format.Flags = format.Flags & ~(txtFormat::CENTER | txtFormat::RIGHT) | txtFormat::LEFT;
				break;
			case mcUiListColumn::AlignRight:
				format.Flags = format.Flags & ~(txtFormat::CENTER | txtFormat::LEFT) | txtFormat::RIGHT;
				break;
			}
		}
		for (int i = 0; i < count; i++) {
			Cell *cell = row <= last && Counts[list] > 0 ? GetCell(row, column, list) : 0;
			Cell *lastCell = fade != 1.0f && Counts[lastList] && row + lastFirst - first <= lastLast ?
				GetCell(row + lastFirst - first, column, lastList) : 0;
			if (Columns[column].HasText) {
				Vector4 color;
				GetItemColor(color, row, cursorRow, lastCursorRow, progress, pulse);
				GetItemColor(lastColor, row + lastFirst - first, cursorRowInLast, lastCursorRowInLast, progress, pulse);
				bool same = cell && lastCell && !wcscmp(cell->Text, lastCell->Text);
				bool fades = !same;
				if (fades) {
					color.w *= fade;
					lastColor.w *= 1.0f - fade;
				}
				if (cell) {
					color.w *= alpha;
					format.SetPosition(0, 0);
					Vector4 textColor = color;
					if (row == MouseRow) {
						textColor.x = Clamp(color.x * 1.35f, 0.0f, 1.0f);
						textColor.y = Clamp(color.y * 1.35f, 0.0f, 1.0f);
						textColor.z = Clamp(color.z * 1.35f, 0.0f, 1.0f);
					}
					format.Color = PackColor(textColor);
					Font->Draw(left, rowY + Columns[column].OffsetY, cell->Text, TextZoom, TextZoom, &format, false, 0);
				}
				if (lastCell && fades == true) {
					lastColor.w *= alpha;
					format.SetPosition(0, 0);
					format.Color = PackColor(lastColor);
					Font->Draw(left, rowY + lastTop - top + Columns[column].OffsetY, lastCell->Text, TextZoom, TextZoom, &format, false, 0);
				}
			} else if (cell && lastCell && cell->Texture == lastCell->Texture) {
				DrawTexture(cell, textureColor, &Columns[column], left, rowY);
			} else {
				Vector4 color = textureColor;
				color.w = textureColor.w * fade;
				Vector4 color2 = textureColor;
				color2.w = textureColor.w * (1.0f - fade);
				DrawTexture(cell, color, &Columns[column], left, rowY);
				DrawTexture(lastCell, color2, &Columns[column], left, rowY + lastTop - top);
			}
			row++;
			rowY += rowHeight;
		}
		left += Columns[column].Width;
	}
	viewport->SetWindow(window.X, window.Y, window.Width, window.Height, window.Near, window.Far);
}

// Was in src/ behind a comment that hid it from match.py: not exact.
// The rows that the mouse wants the cursor to move.
// 0x004621A0
int mcUiListMenu::GetMouseLines(bool &fromWheel)
{
	int list = CurrentList;
	int lines = 0;
	bool clicked = false;
	int mouseX = mcUiMouse::Instance->GetX();
	int mouseY = mcUiMouse::Instance->GetY();
	fromWheel = false;
	int width = 0;
	for (int i = 0; i < ColumnCount; i++)
		width += Columns[i].Width;
	int left = X;
	MouseRow = -1;
	if (left < mouseX && left + width > mouseX && Y < mouseY && Y + BoundingBoxHeight > mouseY) {
		int rowHeight = RowHeight;
		int top, first, last;
		GetVisibleRows(list, Cursors[list].Row, Y, top, first, last);
		int row = first;
		int count = last - first + 1;
		for (int i = 0; i < count; i++) {
			if (left < mouseX && left + width > mouseX && top < mouseY && top + rowHeight > mouseY &&
				!(GetItem(row, list)->Flags & ItemDisabled)) {
				MouseRow = row;
				if (ioMouse::GetPressedButtons() & 1) {
					clicked = true;
					lines = row - Cursors[list].Row;
					Displayf("Clicked on line: %d (%d), itemsToGo: %d", i, row, lines);
					ItemData->Index = row;
					ItemData->Value = (int)GetItem(row, list)->Key;
					SendEvent(mcUiListMenuClicked, datRef<uiEventData>(ItemData));
				}
			}
			top += rowHeight;
			row++;
		}
	}
	if (clicked) {
		if (lines) {
			int step = lines > 0 ? 1 : -1;
			int end = Cursors[list].Row + lines;
			for (int row = Cursors[list].Row; row != end; row += step) {
				if (GetItem(row, list)->Flags & ItemDisabled)
					lines -= step;
			}
		}
	} else if (ioMouse::HasWheel() && ioMouse::GetWheel()) {
		fromWheel = true;
		return ioMouse::GetWheel() > 0 ? -1 : 1;
	}
	return lines;
}
