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

// The register for j + first differs: the exe adds them again each time (14 instructions).
// With the condition j + first < from->Count the test is that of the exe, but the sum gets a variable of its own. About 15 versions.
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

// Two instructions are swapped: the exe drops the last float before it subtracts the distances. About 15 versions.
// 0x00452C70
void mcUiCentralMenu::Blend(const Layout *from, const Layout *to, Layout *result, float t, int line)
{
	result->Lines[line].Rgba.Lerp(t, Colors[from->Lines[line].Color], Colors[to->Lines[line].Color]);
	result->Lines[line].ShadowRgba.Lerp(t, Colors[from->Lines[line].ShadowColor], Colors[to->Lines[line].ShadowColor]);
	result->Lines[line].Position.X = Lerp(t, from->Lines[line].Position.X, to->Lines[line].Position.X);
	result->Lines[line].Position.Y = Lerp(t, from->Lines[line].Position.Y, to->Lines[line].Position.Y);
	result->Lines[line].Height = Lerp(t, from->Lines[line].Height, to->Lines[line].Height);
	result->Lines[line].ScaleX = Lerp(t, from->Lines[line].ScaleX, to->Lines[line].ScaleX);
	result->Lines[line].ScaleY = Lerp(t, from->Lines[line].ScaleY, to->Lines[line].ScaleY);
	result->Lines[line].ShadowX = Lerp(t, from->Lines[line].ShadowX, to->Lines[line].ShadowX);
	result->Lines[line].ShadowY = Lerp(t, from->Lines[line].ShadowY, to->Lines[line].ShadowY);
	result->Lines[line].Distance = Lerp(t, from->Lines[line].Distance, to->Lines[line].Distance);
	result->Lines[line].Selected = to->Lines[line].Selected;
	result->Lines[line].Group = to->Lines[line].Group;
	result->Lines[line].Color = to->Lines[line].Color;
	result->Lines[line].ShadowColor = to->Lines[line].ShadowColor;
}

// Two instructions are swapped in the loop that fills lines (add eax, 0x54 before add edx, 4), and in the loop that draws them the store of
// color.w comes too early. About 15 versions.
// 0x004540F0
void mcUiCentralMenu::DrawLayout(const Layout *layout, int first, int last, float alpha, int parts)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	if (last == -1)
		last = layout->Count - 1;
	const Line *lines[MaxLines];
	Vector4 color;
	int i;
	for (i = first; i <= last; i++) {
		const Line *line = &layout->Lines[i];
		lines[i - first] = line;
	}
	std::sort(lines, lines + (last - first + 1), IsCloser);
	for (i = last - first; i >= 0; i--) {
		option = lines[i]->Group->GetItem(lines[i]->Selected).Option;
		if (parts & DRAW_SHADOWS) {
			color = lines[i]->ShadowRgba;
			color.w *= alpha;
			DrawText(option->GetText(), Font, lines[i]->ShadowX + PosX, lines[i]->ShadowY + PosY, color, lines[i]->ScaleX, lines[i]->ScaleY);
		}
		color = lines[i]->Rgba;
		color.w *= alpha;
		DrawText(option->GetText(), Font, lines[i]->Position.X + PosX, lines[i]->Position.Y + PosY, color, lines[i]->ScaleX, lines[i]->ScaleY);
	}
	if (parts & DRAW_UP) {
		color = layout->Up.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowUp.Texture, layout->Up.Position.X + PosX, layout->Up.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_DOWN) {
		color = layout->Down.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowDown.Texture, layout->Down.Position.X + PosX, layout->Down.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_LEFT) {
		color = layout->Left.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowLeft.Texture, layout->Left.Position.X + PosX, layout->Left.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
	if (parts & DRAW_RIGHT) {
		color = layout->Right.Rgba;
		color.w *= alpha;
		DrawArrow(ArrowRight.Texture, layout->Right.Position.X + PosX, layout->Right.Position.Y + PosY, color, FontScaling[0] * 0.85f);
	}
}

// Only the registers of the loop that fills lines differ (ecx and edx), and the padding before the second loop.
// 0x00454460
void mcUiCentralMenu::DrawTrail(const Layout *layout, int first, int last, int parts, int count, const BlurFrame *frames)
{
	datRef<mcUiFlowControl::SelectionOption> option;
	SortedLine lines[MaxLines];
	int i;
	for (i = first; i <= last; i++) {
		lines[i - first] = SortedLine(i, &layout->Lines[i]);
	}
	std::sort(lines, lines + (last - first + 1), IsLineCloser);
	for (i = last - first; i >= 0; i--) {
		SortedLine &line = lines[i];
		float scaleX = line.Item->ScaleX;
		float scaleY = line.Item->ScaleY;
		option = line.Item->Group->GetItem(line.Item->Selected).Option;
		DrawTrail(count, frames, line.Index, option->GetText(), Font, scaleX, scaleY);
	}
	for (i = count - 1; i >= 0; i--) {
		if (parts & DRAW_UP)
			DrawArrow(ArrowUp.Texture, frames[i].Up.Position.X + PosX, frames[i].Up.Position.Y + PosY, frames[i].Up.Rgba, FontScaling[0] * 0.85f);
		if (parts & DRAW_DOWN)
			DrawArrow(ArrowDown.Texture, frames[i].Down.Position.X + PosX, frames[i].Down.Position.Y + PosY, frames[i].Down.Rgba,
				FontScaling[0] * 0.85f);
		if (parts & DRAW_LEFT)
			DrawArrow(ArrowLeft.Texture, frames[i].Left.Position.X + PosX, frames[i].Left.Position.Y + PosY, frames[i].Left.Rgba,
				FontScaling[0] * 0.85f);
		if (parts & DRAW_RIGHT)
			DrawArrow(ArrowRight.Texture, frames[i].Right.Position.X + PosX, frames[i].Right.Position.Y + PosY, frames[i].Right.Rgba,
				FontScaling[0] * 0.85f);
	}
}
