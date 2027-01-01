// Not exact, but close. The rest of the file is in src/mcui/centralmenu.c.
#include "mcui/centralmenu.h"
#include "mcui/mouse.h"
#include "mcaudio/mcaudiomgr.h"
#include "mcaudio/mcvolumegroup.h"
#include "core/output.h"
#include "data/parser.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/draw.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "input/mouse.h"
#include "snd_control/control.h"
#include "text/drawbuffer.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "ui/string.h"
#include "vector/mathutil.h"

#include <algorithm>
#include <math.h>

inline int Lerp(float t, int a, int b)
{
	return (int)(a + (b - a) * t);
}

// Slides the lines from one layout to the other. Same length (274 and 272 instructions), 16 lines differ: the exe tests j + first < from->Count and adds
// them again at every use. With that condition (for, while, a second counter i++, j++) the sum gets a variable of its own and the distance is 74 to 120
// lines. About 40 versions in all.
// 0x00451440
void mcUiCentralMenu::Slide(const Layout *from, const Layout *to, BlurFrame *result, float start, float length, float time, float delay,
	int first, float alpha)
{
	float t = EaseInOut(Min(1.0f, Max(0.0f, (time - start) / length)));
	Blend(from->Up, to->Up, result->Up, t, alpha);
	int i;
	for (i = 0; i < first; i++) {
		Blend(from, to, result, t, i, alpha);
		if (from->Current == i) {
			Blend(from->Left, to->Left, result->Left, t, alpha);
			Blend(from->Right, to->Right, result->Right, t, alpha);
		}
	}
	int j;
	for (j = 0; j < from->Count - first; j++) {
		float lineDelay = j * delay;
		float lineLength = length - lineDelay;
		if (lineLength > 0.0f) {
			t = EaseInOut(Min(Max(0.0f, (time - (lineDelay + start)) / lineLength), 1.0f));
		} else {
			t = 1.0f;
			Warningf("Slide anim: the sum of line delay is larger than the over all duration of the animation.");
		}
		i = j + first;
		Blend(from, to, result, t, i, alpha);
		if (from->Current == i) {
			Blend(from->Left, to->Left, result->Left, t, alpha);
			Blend(from->Right, to->Right, result->Right, t, alpha);
		}
	}
	float lineDelay = j * delay;
	float lineLength = length - lineDelay;
	if (lineLength > 0.0f) {
		t = EaseInOut(Min(1.0f, Max(0.0f, (time - (lineDelay + start)) / lineLength)));
	} else {
		t = 1.0f;
		Warningf("Slide anim: the sum of line delay is larger than the over all duration of the animation.");
	}
	Blend(from->Down, to->Down, result->Down, t, alpha);
}
