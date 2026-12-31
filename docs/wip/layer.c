// Functions of src/mcgame/layer.c that are not EXACT yet; they need its includes and these.
#include "data/random.h"
#include "data/timemgr.h"
#include "gfx/bitmap.h"
#include "gfx/color.h"
#include "gfx/image.h"
#include "gfx/pipeline.h"
#include "gfx/update.h"
#include "mcgame/layermgr.h"
#include "mcgame/mcdata.h"
#include "text/fonttex.h"
#include "text/format.h"
#include "text/stringdata.h"
#include "text/stringtable.h"

// A function without code, which LINK merged with others like it.
void FUN_005c3560();

// mcLayer::DisplayLoadingText: 14 lines differ, all in SetAlign and SetBox: retail has the flags in eax, the height in ecx and the
// width in edx, and stores the flags first.
// 0x00409220
void mcLayer::DisplayLoadingText(char text)
{
	gfxBeginFrame(false);
	txtFormat format;
	txtStringData *string;
	format.Flags = 0;
	txtFontTex *font = txtGetFontTex("navigator_large", false);
	if (text) {
		DefaultFontName = "navigator_large";
		STRINGTABLE.Load("mcloadstrings", LanguageID, 3, false);
		format.SetAlign(txtFormat::CENTER);
		format.Color = 0xFFBFE6F5;
		format.SetBox(0, gfxPipeline::m_iHeight, 0, gfxPipeline::m_iWidth);
		if (text == TEXT_TUTORIAL) {
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_1");
			font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_2");
			font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("tutorial_text_3");
			font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
		} else if (text == TEXT_COPRACE) {
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_1");
			font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_2");
			font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("coprace_text_3");
			font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
		}
		format.SetPosition(0, 0);
		string = STRINGTABLE.Get("press_start_to_continue");
		font->Draw(5, 390, string->Text, 1.0f, 1.0f, &format, false, 0);
	}
	gfxEndFrame();
	FUN_005c3560();
	txtFreeFontTex(font);
	STRINGTABLE.Kill();
}

// mcLayer::DisplayLoadingScreen: written once, not worked on; differs from the start.
// 0x00409500
void mcLayer::DisplayLoadingScreen(char text, bool nextRace)
{
	bool hasStrings = false;
	txtFontTex *font = txtGetFontTex("navigator_large", false);
	if (text) {
		DefaultFontName = "navigator_large";
		STRINGTABLE.Load("mcloadstrings", LanguageID, 3, false);
		hasStrings = true;
	}

	gfxBitmap *bitmap = 0;
	const mcRaceConfig *race = nextRace ? &NextRace : &CurrentRace;
	char name[256];
	if (this == mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_FRONTEND)) {
		formatf(name, sizeof(name), "ui_loadfrontend");
	} else if (this == mcLayerMgr::Get()->GetLayer(mcLayerMgr::LAYER_RACE_EDITOR)) {
		formatf(name, sizeof(name), "ui_loadscreen_raceeditor");
	} else if (race->Unknown159) {
		LocalRandom.SetSeed(datTimeManager::GetFrameCount());
		int number = LocalRandom.irand() % 7;
		if (number < 0)
			number = -number;
		if (race->City == mcRaceConfig::CITY_LA)
			formatf(name, sizeof(name), "ui_loadscreen_la_0%d", number);
		else if (race->City == mcRaceConfig::CITY_PARIS)
			formatf(name, sizeof(name), "ui_loadscreen_paris_0%d", number);
		else
			formatf(name, sizeof(name), "ui_loadscreen_tokyo_0%d", number);
		Displayf("Loading screen name: %s", name);
	} else if (strlen(race->LoadingScreen)) {
		if (!strncmp(race->LoadingScreen, "moses_first_follow_ls", 15) || race->Unknown338 > 1)
			formatf(name, sizeof(name), "%s", race->LoadingScreen);
		else
			formatf(name, sizeof(name), "%s", race->LoadingScreen);
	} else if (strlen(race->RaceName)) {
		formatf(name, sizeof(name), "%s_ls", race->RaceName);
	} else if (stricmp(CityNames[race->City], CityNames[mcRaceConfig::CITY_NONE])) {
		formatf(name, sizeof(name), "%s_ls", CityNames[race->City]);
	}

	gfxImage *image = gfxLoadTargaImage(name, false);
	if (!image)
		Warningf("mcLayer::DisplayLoadingScreen: unable to load image: >%s<", name);

	// Once for each buffer of the screen.
	for (int i = 0; i < 2; i++) {
		gfxBeginFrame(true);
		if (image) {
			float imageHeight = image->Height;
			float imageWidth = image->Width;
			float scaleY = gfxPipeline::m_iHeight / imageHeight;
			float scaleX = gfxPipeline::m_iWidth / imageWidth;
			float scale = scaleY > scaleX ? scaleX : scaleY;
			int height = (int)(imageHeight * scale);
			int width = (int)(imageWidth * scale);
			if (scale > 1.001f || scale < 0.999f)
				image->Scale(width, height);
			gfxPipeline::Clear(7, PackColor(0.0f, 0.0f, 0.0f, 1.0f), 1.0f, 0);
			if (!bitmap) {
				bitmap = gfxBitmap::Create(image);
				if (!bitmap)
					Warningf("mcLayer::DisplayLoadingScreen: failed to create gfxBitmap for image: >%s<", name);
			}
			if (bitmap)
				gfxPipeline::CopyBitmap((gfxPipeline::m_iWidth - bitmap->Width) >> 1, (gfxPipeline::m_iHeight - bitmap->Height) >> 1, bitmap);
			image->Release();
		}

		txtFormat format;
	txtStringData *string;
		format.Flags = 0;
		if (text) {
			format.SetAlign(txtFormat::CENTER);
			format.Color = 0xFFBFE6F5;
			format.SetBox(0, gfxPipeline::m_iHeight, 0, gfxPipeline::m_iWidth);
			if (text == TEXT_TUTORIAL) {
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_1");
				font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_2");
				font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("tutorial_text_3");
				font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
			} else if (text == TEXT_COPRACE) {
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_1");
				font->Draw(5, 316, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_2");
				font->Draw(5, 333, string->Text, 1.0f, 1.0f, &format, false, 0);
				format.SetPosition(0, 0);
				string = STRINGTABLE.Get("coprace_text_3");
				font->Draw(5, 350, string->Text, 1.0f, 1.0f, &format, false, 0);
			}
			format.SetPosition(0, 0);
			string = STRINGTABLE.Get("press_start_to_continue");
			font->Draw(5, 390, string->Text, 1.0f, 1.0f, &format, false, 0);
		}
		gfxEndFrame();
		FUN_005c3560();
	}

	txtFreeFontTex(font);
	if (hasStrings)
		STRINGTABLE.Kill();
	if (bitmap)
		bitmap->Release();
}
