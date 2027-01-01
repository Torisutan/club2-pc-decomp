// Right size, 55 changed lines after about 20 versions: in the loop over the pictures the counter and the pointer have each other's
// register (edi and ebp), and so do ecx and edx from the first color on.
#include "mcui/perimeter.h"
#include "input/mouse.h"
#include "mcui/mouse.h"
#include "ui/base.h"

// mcUiPerimeter::Update: in the loop over the pictures i and the pointer are in edi and ebp, in the exe the other way round; all other differences are
// registers that follow from it, and one push that stands earlier (5 lines with registers masked).
// 14 variants: copies of the color (Set, =, member by member), a reference or uiRef for the picture, pictures as pointer to Items or without a local,
// one i for both loops or two, if/else for the color.
// 0x0045BAE0
void mcUiPerimeter::Update()
{
	Images *pictures = Pictures;
	int width = RenderWidth;
	if (IsActive()) {
		mcUiMouse *mouse = mcUiMouse::Instance;
		int mouseX = mouse->GetX();
		int mouseY = mouse->GetY();
		pictures->Items[ImageTopLeftExt]->SetPosition((int)TopPosX, (int)TopPosY);
		pictures->Items[ImageTopLeft]->SetPosition((int)TopPosX + width / 2, (int)TopPosY);
		pictures->Items[ImageTopRight]->SetPosition((int)TopPosX + width, (int)TopPosY);
		pictures->Items[ImageBottomLeft]->SetPosition((int)BottomPosX, (int)BottomPosY);
		pictures->Items[ImageBottomRight]->SetPosition((int)BottomPosX + width / 2, (int)BottomPosY);
		pictures->Items[ImageBarTopLeft]->SetPosition(0, (int)TopPosY + TopBarOffsetY);
		pictures->Items[ImageBarTopRight]->SetPosition(width / 2, (int)TopPosY + TopBarOffsetY);
		pictures->Items[ImageBarBottomLeft]->SetPosition(0, (int)BottomPosY + BottomBarOffsetY);
		pictures->Items[ImageBarBottomRight]->SetPosition(width / 2, (int)BottomPosY + BottomBarOffsetY);
		pictures->Items[ImageGlowTop]->SetPosition((int)TopPosX, (int)TopPosY + TopGlowOffsetY);
		pictures->Items[ImageGlowBottom]->SetPosition((int)BottomPosX, (int)BottomPosY + BottomGlowOffsetY);
		int i;
		for (i = 0; i < ImageCount; i++) {
			const Vector4 *color = i < ImageBarTopLeft ? &Color : i < ImageGlowTop ? &BarColor : &GlowColor;
			Vector4 topBarColor, bottomBarColor;
			if (i == ImageBarBottomLeft || i == ImageBarBottomRight) {
				bottomBarColor.Set(*color);
				bottomBarColor.w *= BottomBarOpacity;
				color = &bottomBarColor;
			} else if (i == ImageBarTopLeft || i == ImageBarTopRight) {
				topBarColor.Set(*color);
				topBarColor.w *= TopBarOpacity;
				color = &topBarColor;
			}
			pictures->Items[i]->SetBlendColor(*color, 0);
			pictures->Items[i]->SetVisible(PicturesVisible);
		}
		for (i = 0; i < ButtonCount; i++) {
			Buttons[i]->Update();
			Buttons[i]->Highlighted = false;
			if (Buttons[i]->IsAt(mouseX, mouseY)) {
				Button *button = Buttons[i];
				if (button->ReceiverId) {
					button->Highlighted = true;
					if (ioMouse::GetPressedButtons() & 1) {
						uiRef<uiWidget> receiver = uiBase::Get()->Find(button->ReceiverId, 0);
						if (receiver)
							Call(receiver, button->Method, this, button->Event, 0);
					}
				}
			}
		}
	}
	uiGroup::Update();
}
