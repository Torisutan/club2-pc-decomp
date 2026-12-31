// Not exact: a function of src/mchud/hudClock.c.
#include "mchud/hudClock.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "mcgame/racemgr.h"
#include "mcgame/racestate.h"
#include "text/fonttex.h"
#include "text/stringtable.h"

// every byte agrees, only the callee differs in name: match.py does not know that 0x0044F940 is the inline overload txtFontTex::Draw(int, int, text, format, ...) of text/fonttex.h.
// 0x004A43E0
void mcHudClock::Draw()
{
	USES_UNICODE;
	if (!Visible)
		return;
	if (Race && !Race->Timed && Race->Type != 0 && Race->Type != 1 && Race->Type != 2 && Race->Type != 3) {
		mcPlayerProgress *progress = &Race->Players[Player];
		const mcHudClockSharedNumViewports *shared = SharedNumViewports.operator->();
		Time = RACESTATE->GetTime();
		if (progress->Finished)
			Time = progress->Time;
		int minutes = (int)(Time / 60.0f);
		int seconds = (int)Time % 60;
		int hundredths = (int)(Time * 100.0f) % 100;
		if (Time < 1.0e-8f) {
			minutes = 0;
			seconds = 0;
			hundredths = 0;
		} else if (minutes > 99) {
			minutes = 99;
			seconds = 59;
			hundredths = 99;
		}
		SetFormat();
		Format.SetFixedWidth(false);
		Format.SetAlign(txtFormat::CENTER);
		Format.Color = PackColor(Shared->RegularColor);
		Format.SetScale(shared->MainScale, shared->MainScale);
		Format.SetPosition(0, 0);
		char text[40];
		formatf(text, sizeof(text), "%i:%02i:%02i", minutes, seconds, hundredths);
		const wchar_t *wide = UNICODE_COPY(text);
		Font->Draw(X, Y, wide, &Format, false, 0);
	}
}
