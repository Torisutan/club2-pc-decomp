// The file name (bigicons.c), mcUiBigIcons, RenderIcon and PrepareForUsage are in the exe. The other names are ours. Only what other files
// use is declared.
#ifndef MCUI_BIGICONS_H
#define MCUI_BIGICONS_H

#include "mcui/vehicle3d.h"
#include "vector/vector4.h"

// Shows a large picture of the selected option.
class mcUiBigIcons : public mcUiIconBase {
public:
	mcUiBigIcons(const char *name, int priority);        // 0x004660F0

	virtual void Update();
	virtual void Draw();
	virtual void Init();
	virtual void FileIO(datParser &parser);
	virtual const char *GetClassName() { return "mcUiBigIcons"; }
	virtual bool IsClass(const char *name) { if (!strcmp("mcUiBigIcons", name)) return true; return mcUiIconBase::IsClass(name); }

	virtual void Show();
	virtual void Hide();
	virtual void PrepareForUsage();
	virtual bool Unknown38();
	virtual void Unknown39();
	virtual bool Unknown40(int icon, int);
	virtual void RenderIcon();
	virtual void PlaySound();
	virtual void SetColor(const Vector4 &color, int style);

	// Returns the index of the style, for SetColor. scale is a guess.
	int AddStyle(const char *name, int scale);           // 0x00465E70

private:
	int Unknown7C[0x821];
};

#endif
