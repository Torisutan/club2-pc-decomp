// Not exact: one function of src/mcfe/credits.c, where the rest of the file is.
// One instruction differs in its place: the exe saves the address of Text1 on the stack after the two stores of SetPosition, this before them.
#include "mcfe/credits.h"
#include "mcfe/hub.h"
#include "data/unicode.h"
#include "gfx/color.h"
#include "text/fonttex.h"
#include "ui/windowedrendering.h"

// 0x00444100
void mcFeGameCredits::Draw()
{
	USES_UNICODE;
	for (int layer = 0; layer < LayerCount; layer++) {
		if (!Visible && layer != LayerCurrent)
			continue;
		if (Phase == PhaseWaiting)
			continue;
		if (Phase == PhaseFirst && layer != LayerCurrent)
			continue;

		Entry *entry;
		float scale;
		if (layer == LayerNext) {
			entry = NextPage;
			scale = Scales[LayerNext];
			Format.Color = PackColor255(Colors[LayerNext]);
		} else if (layer == LayerCurrent) {
			entry = CurrentPage;
			scale = Scales[LayerCurrent];
			Format.Color = PackColor255(Colors[LayerCurrent]);
		} else {
			entry = PreviousPage;
			scale = Scales[LayerPrevious];
			Format.Color = PackColor255(Colors[LayerPrevious]);
		}
		int width = HUB->GetWindowMaster()->GetTextureWidth();
		width -= 25;
		int height = HUB->GetWindowMaster()->GetTextureHeight();
		Format.SetBox(0, height, 0, width);
		TitleTop = 100.0f;
		TopLeft.y = 115.0f;
		Format.SetAlign(txtFormat::CENTER);
		Format.SetPosition(0, 0);
		Font->Draw(0.0f, TitleTop, UNICODE_COPY(entry->Title), scale, scale, &Format, false, 0);

		unsigned char page = entry->Page;
		do {
			if (entry->Page != page)
				break;
			float y = entry->Row * RowHeight + TopLeft.y;
			if (layer == LayerNext) {
				scale = Scales[LayerNext];
				Format.Color = PackColor255(Colors[LayerNext]);
			} else if (layer == LayerCurrent) {
				scale = Scales[LayerCurrent];
				Format.Color = PackColor255(Colors[LayerCurrent]);
			} else {
				scale = Scales[LayerPrevious];
				Format.Color = PackColor255(Colors[LayerPrevious]);
			}
			Format.SetPosition(0, 0);
			const char *name = entry->Name;
			Font->Draw(0.0f, y, UNICODE_COPY(name), scale, scale, &Format, false, 0);
			if (entry->NumLines > 0) {
				y += 17.0f;
				if (layer == LayerNext)
					Format.Color = PackColor255(TextColors[LayerNext]);
				else if (layer == LayerCurrent)
					Format.Color = PackColor255(TextColors[LayerCurrent]);
				else
					Format.Color = PackColor255(TextColors[LayerPrevious]);
				const char *text1 = entry->Text1;
				Format.SetPosition(0, 0);
				Font->Draw(0.0f, y, UNICODE_COPY(text1), scale - 0.1f, scale, &Format, false, 0);
			}
			if (entry->NumLines == 2) {
				y += 15.0f;
				Format.SetPosition(0, 0);
				const char *text2 = entry->Text2;
				Font->Draw(0.0f, y, UNICODE_COPY(text2), scale - 0.1f, scale, &Format, false, 0);
			}
			entry = entry->Next;
		} while (entry);
	}
	mcUiGroup::Draw();
}
