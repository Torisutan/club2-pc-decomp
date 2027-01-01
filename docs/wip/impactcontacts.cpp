// Not exact yet, from src/age/ph/impactcontacts.cpp.
#include "ph/impact.h"

// Not exact, 9 variants: retail keeps the index of the deep contact in ecx and direction in edi, we get edi and edx; the order
// of the terms of the products follows from that.
// Looks for a new contact that is not deep compared to direction. Then those go away that point against it and against direction.
// Round 9: Length2()/DotProduct() in places: 215 lines.
// 0x005A00E0
void phImpact::RemoveOpposite(const Vector3 &direction)
{
	int count = NumOldContacts;
	if (NumContacts - count < 2)
		return;
	int i;
	for (int best = count; best < NumContacts; best++) {
		const Vector3 &normal = Contacts[best].Normal;
		if (normal.Dot(direction) * 1.5f > Contacts[best].Depth) {
			for (; count < best; count++) {
				if (normal.Dot(Contacts[count].Normal) < -1e-6f && direction.DotProduct(Contacts[count].Normal) < 0.0f) {
					for (int i = count + 1; i < best; i++) {
						if (normal.Dot(Contacts[i].Normal) >= -1e-6f) {
							Contacts[count] = Contacts[i];
							count = i;
						}
					}
					if (count < best)
						Contacts[count] = Contacts[best];
					break;
				}
			}
			count++;
			for (i = best + 1; i < NumContacts; i++) {
				if (direction.Dot(Contacts[i].Normal) > 0.0f || normal.Dot(Contacts[i].Normal) >= -1e-6f) {
					if (count != i)
						Contacts[count] = Contacts[i];
					count++;
				}
			}
			NumContacts = count;
			return;
		}
	}
}
