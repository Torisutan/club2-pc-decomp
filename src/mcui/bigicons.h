// The file name (bigicons.c), mcUiBigIcons, RenderIcon and PrepareForUsage are in the exe. The other names are ours. Only what other files
// use is declared.
#ifndef MCUI_BIGICONS_H
#define MCUI_BIGICONS_H

#include "mcui/iconbase.h"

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
	virtual void Select(datRef<mcUiFlowControl::SelectionGroup> group, datRef<mcUiFlowControl::SelectionOption> option, bool start);
	virtual bool IsLoaded(int icon, bool current);
	virtual void RenderIcon(int icon, float alpha, bool current);
	virtual void PlayIconSound();
	virtual void SetColor(const Vector4 &color, int style);

	// Returns the index of the style, for SetColor. scale is a guess.
	int AddStyle(const char *name, int scale);           // 0x00465E70
	// picture is the number that the options have, -1 for those without a picture of their own.
	void AddPicture(int pictures, const char *name, int style, int picture);	// 0x00465ED0

private:
	int Unknown7C[0x821];
};

#endif
