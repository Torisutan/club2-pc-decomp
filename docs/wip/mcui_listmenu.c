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
