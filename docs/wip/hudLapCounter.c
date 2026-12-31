// Not exact: a function of src/mchud/hudLapCounter.c.
#include "mchud/hudLapCounter.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/playermgr.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "mchud/hud.h"
#include "mchud/splash.h"
#include "text/fonttex.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

// stack slots only: retail has the first local (width) at ebp-0x10, ours at ebp-0xC.
// 0x004A35F0
void hudLapCounter::Draw()
{
	USES_UNICODE;
	if (!Visible || !Race)
		return;
	switch (Race->Type) {
	case 0:
	case 1:
	case 2:
	case 3:
	case 10:
	case 11:
		return;
	}
	const hudLapCounterSharedNumViewports *shared = SharedNumViewports.operator->();
	if (NumLaps > 1) {
		SetFormat();
		Format.Color = PackColor(Shared->RegularColor);
		Format.SetScale(shared->DescScale, shared->DescScale);
		Format.SetPosition(0, 0);
		const wchar_t *title = STRINGTABLE.Get("Lap")->Text;
		Font->Draw(X, Y, title, &Format, false, 0);
		int width = 0;
		int height = 0;
		Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
		char text[40];
		formatf(text, sizeof(text), "%d/%d", Lap, NumLaps);
		const wchar_t *wide = UNICODE_COPY(text);
		Format.SetPosition(0, 0);
		Format.SetScale(shared->MainScale, shared->MainScale);
		Font->Draw(X, Y + height, wide, &Format, false, 0);

		SetFormat();
		int y = SecondY;
		Format.SetScale(shared->DescScale, shared->DescScale);
		Format.SetPosition(0, 0);
		title = STRINGTABLE.Get("CurrentLap")->Text;
		Font->Draw(SecondX, y, title, &Format, false, 0);
		Font->Measure(width, height, title, 1.0f, 1.0f, &Format);
		if (LapTime > 0.0f) {
			int minutes = (int)(LapTime / 60.0f);
			int seconds = (int)LapTime % 60;
			int hundredths = (int)(LapTime * 100.0f) % 100;
			if (minutes > 99) {
				minutes = 99;
				seconds = 59;
				hundredths = 99;
			}
			formatf(text, sizeof(text), "%i:%02i:%02i", minutes, seconds, hundredths);
			wide = UNICODE_COPY(text);
		} else
			wide = UNICODE_COPY("0.00\n");
		Format.SetPosition(0, 0);
		Format.SetScale(shared->MainScale, shared->MainScale);
		Font->Draw(SecondX, y + height, wide, &Format, false, 0);
		Font->Measure(width, height, wide, 1.0f, 1.0f, &Format);
		if (NewBest) {
			NewBest = false;
			if (LastLap > 0) {
				hudSplashMgr *splash = GetPlayer(Player)->GetHud()->GetSplash();
				int minutes = (int)(BestTime / 60.0f);
				int seconds = (int)BestTime % 60;
				int hundredths = (int)(BestTime * 100.0f) % 100;
				if (minutes > 99) {
					minutes = 99;
					seconds = 59;
					hundredths = 99;
				}
				formatf(text, sizeof(text), " %i:%02i:%02i", minutes, seconds, hundredths);
				wchar_t message[64];
				wide = UNICODE_COPY(text);
				swprintf(message, UNICODE_COPY("%s %s"), STRINGTABLE.Get("Best Lap:")->Text, wide);
				splash->SetText(12, message);
				if (!splash->IsActive(12))
					splash->Start(12);
			}
		}
	}
}
