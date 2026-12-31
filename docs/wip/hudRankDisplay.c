// Not exact: a function of src/mchud/hudRankDisplay.c.
#include "mchud/hudRankDisplay.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/mcdata.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racer.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

// retail clears eax before NumRacers = 0 and stores eax; ours stores the constant 0 first and clears eax later, which also moves the loop alignment.
// 0x004A3DC0
void hudRankDisplay::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	if (Race && Race->Type != 0 && Race->Type != 1 && Race->Type != 2 && Race->Type != 3) {
		const hudRankDisplaySharedNumViewports *shared = SharedNumViewports.operator->();
		if (CurrentRace.Unknown159) {
			NumRacers = 0;
			for (int i = 0; i < CurrentRace.NumPlayers; i++) {
				if (PLAYERMGR->IsValid(i) || Race->Players[i].Finished)
					NumRacers++;
			}
		} else if (NumRacers < 0)
			NumRacers = RACERS->Count;
		if (FUN_0053d6d0(Race->Type)) {
			mcPlayerProgress *progress = &Race->Players[Player];
			if (NumRacers != 1) {
				Format.SetScale(shared->DescScale, shared->DescScale);
				Format.SetPosition(0, 0);
				Format.Color = PackColor(Shared->RegularColor);
				const wchar_t *title = STRINGTABLE.Get("Position")->Text;
				Font->Draw(X, Y, title, &Format, false, 0);
				int width = 0;
				int height = 0;
				Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
				Format.SetScale(shared->MainScale, shared->MainScale);
				Format.SetPosition(0, 0);
				char text[30];
				formatf(text, sizeof(text), "%d/%d", progress->Place, NumRacers);
				Font->Draw(X, Y + height, UNICODE_COPY(text), &Format, false, 0);
			}
		} else if (Race->Type == 13 && NumRacers != 1) {
			Format.SetScale(shared->DescScale, shared->DescScale);
			Format.SetPosition(0, 0);
			Format.Color = PackColor(Shared->RegularColor);
			const wchar_t *title = STRINGTABLE.Get("HE_Num_Destroyed")->Text;
			Font->Draw(X, Y, title, &Format, false, 0);
			int width = 0;
			int height = 0;
			Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
			Format.SetScale(shared->MainScale, shared->MainScale);
			Format.SetPosition(0, 0);
			char text[30];
			formatf(text, sizeof(text), "%d/%d", ((mcRaceUnknown13 *)Race)->FUN_004951f0(), NumRacers - 1);
			Font->Draw(X, Y + height, UNICODE_COPY(text), &Format, false, 0);
		}
	}
}
