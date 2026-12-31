// The file name (flowcontrol.c) and mcUiFlowControl::SelectionGroup are in the exe. SelectionOption and the names of its methods that set
// something are from mc2hook, mc2hook/age/ui/flowctrl.h (MIT). The other names are ours. Only what other files use is declared.
#ifndef MCUI_FLOWCONTROL_H
#define MCUI_FLOWCONTROL_H

#include "data/base.h"
#include "data/refcount.h"

#include <vector>
#include <wchar.h>

class gfxTexture;

// Menus that lead to each other.
class mcUiFlowControl : public datRefCount {
public:
	// What can be chosen in a group.
	class SelectionOption : public datRefCount {
	public:
		void SetText(const wchar_t *text, bool copy);        // 0x0044B930
		void SetValue(int value);                            // 0x0044BA70
		void FUN_004b28c0(int value);                        // sets Unknown24

		bool OwnsText;                                       // +0x08
		wchar_t *Text;                                       // +0x0C
		wchar_t *HelpText;                                   // +0x10
		gfxTexture *Icon;                                    // +0x14
		bool HasValue;                                       // +0x18
		int Value;                                           // +0x1C
		int Unknown20;
		int Unknown24;
		bool Disabled;                                       // +0x28
		int Unknown2C[2];
	};

	// A line of a menu, and the options for it.
	class SelectionGroup : public datRefCount {
	public:
		struct Item {
			datRef<SelectionOption> Option;                  // +0x00
			datRef<SelectionGroup> Group;                    // +0x04, where the option leads to
			int Unknown08[2];
		};

		SelectionGroup(int, int, const char *title = 0);     // 0x0044CFF0

		Item &GetItem(int index);                            // 0x0044C030
		Item &GetSelectedItem();                             // 0x0044C050
		datRef<SelectionOption> FindOption(int value);       // 0x0044C060
		// These copy the text, which is one of the string table if it is not wide. help: also takes the text with "_Help" after its name.
		Item &AddOption(const char *text, const char *icon, int value, datRef<SelectionGroup> group, int, bool help);	// 0x0044D1F0
		Item &AddOption(const wchar_t *text, const char *icon, int value, datRef<SelectionGroup> group, int, const char *help);	// 0x0044D300
		void SetNext(datRef<SelectionGroup> next);           // 0x0044BE70
		// A method that returns the next group, in place of Next.
		typedef datRef<SelectionGroup> (datBase::*NextMethod)(const datRef<SelectionGroup> &group, int);
		void SetNextMethod(NextMethod method, datBase *object);	// 0x0044BA90
		void SelectValue(int value);                         // 0x0044C110
		void Select(int index);                              // 0x0044C410
		void SkipDisabled();                                 // 0x0044C4D0, goes on to the next option that can be chosen

		int Unknown08[2];
		int Selected;                                        // +0x10
		std::vector<Item> Items;                             // +0x14
		datRef<SelectionGroup> Next;                         // +0x24
		NextMethod GetNext;                                  // +0x28
		datBase *NextObject;                                 // +0x2C
		int Unknown30[7];
		wchar_t *Title;                                      // +0x4C
		bool Unknown50;                                      // +0x50
	};

	mcUiFlowControl();                                       // 0x0044BD20

	void SetFirstGroup(datRef<SelectionGroup> group);        // 0x0044BDC0
	void Reset();                                            // 0x0044CAE0, goes back to the first group

	int Unknown08[2];
	datRef<SelectionGroup> FirstGroup;                       // +0x10
	datRef<SelectionGroup> CurrentGroup;                     // +0x14
	int Unknown18;
};

#endif
