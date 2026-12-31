#include "ph/contactmgr.h"

// 0x00593080
phContactMgr::~phContactMgr()
{
	delete[] Contacts;
	delete[] Unknown14;
}

// 0x005930A0
void phContactMgr::ClearHash()
{
	for (int i = 0; i < HashSize; i++) {
		Contacts[i].Previous = phContact::NONE;
		Contacts[i].Next = phContact::NONE;
	}
	NumContacts = HashSize;
}

// 0x005930E0
int phContactMgr::GetHash(int type, int indexA, int indexB, int instA, int instB) const
{
	int hash = 0;
	switch (type) {
	case phImpactContact::EDGE_EDGE:
		if (instA < instB)
			hash = indexA + indexB * 17 + instA * 307 + instB * 10007;
		else
			hash = indexB + indexA * 17 + instB * 307 + instA * 10007;
		break;
	case phImpactContact::POINT_FACE:
		hash = indexA + instA * 17 + instB * 307;
		break;
	case phImpactContact::FACE_POINT:
		hash = indexB + instB * 17 + instA * 307;
		break;
	}
	if (hash < 0)
		hash = -hash;
	return HashSize ? hash % HashSize : 0;
}

// 0x00593440
int phContactMgr::Find(int list, const phImpact &impact, int index) const
{
	const phContact *contact = &Contacts[list];
	if (contact->Next < 0)
		return phContact::NONE;
	while (!contact->IsSame(impact, index)) {
		list = contact->Next;
		if (list < HashSize)
			return phContact::NONE;
		contact = &Contacts[list];
	}
	return list;
}
