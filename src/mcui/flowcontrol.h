// The file name (flowcontrol.c) and mcUiFlowControl::SelectionGroup are in the exe. SelectionOption and the names of its methods that set
// something are from mc2hook, mc2hook/age/ui/flowctrl.h (MIT). The other names are ours. Only what other files use is declared.
#ifndef MCUI_FLOWCONTROL_H
#define MCUI_FLOWCONTROL_H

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

		Item &GetItem(int index);                            // 0x0044C030
		Item &GetSelectedItem();                             // 0x0044C050
		datRef<SelectionOption> FindOption(int value);       // 0x0044C060
		void SelectValue(int value);                         // 0x0044C110
		void Select(int index);                              // 0x0044C410
		void SkipDisabled();                                 // 0x0044C4D0, goes on to the next option that can be chosen

		int Unknown08[2];
		int Selected;                                        // +0x10
		std::vector<Item> Items;                             // +0x14
		datRef<SelectionGroup> Next;                         // +0x24
		int Unknown28[11];
	};

	void Reset();                                            // 0x0044CAE0, goes back to the first group

	int Unknown08[2];
	datRef<SelectionGroup> FirstGroup;                       // +0x10
	datRef<SelectionGroup> CurrentGroup;                     // +0x14
	int Unknown18;
};

#endif
