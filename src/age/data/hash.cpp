#include "data/hash.h"
#include <string.h>

extern void (*EnterStringHeap)();
extern void (*LeaveStringHeap)();

// 0x00611DD0
void HashTable::AddToList()
{
	if (!Next) {
		Next = First;
		First = this;
	}
}

// 0x00611DF0
void HashTable::MakePermanent()
{
	HashTable **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	*link = Next;
	Next = 0;
}

// 0x00611F40
int HashTable::ComputePrime(int size)
{
	if (size % 2 == 0)
		size++;
	for (;;) {
		int i;
		for (i = 3; i <= size >> 1; i += 2)
			if (size % i == 0)
				goto next;
		if (i != size)
			return size;
		continue;
next:
		size += 2;
	}
}

// 0x00612010
bool HashTable::GetFirstEntry(HashPosition &position)
{
	if (Table) {
		HashEntry *entry = GetEntry(0);
		if (entry) {
			position.Index = 0;
			position.Name = entry->Name;
			position.Data = entry->Data;
			return true;
		}
	}
	return false;
}

// 0x00612050
bool HashTable::GetNextEntry(HashPosition &position)
{
	int index = position.Index;
	HashEntry *entry = GetEntry(index + 1);
	if (entry) {
		position.Index = index + 1;
		position.Name = entry->Name;
		position.Data = entry->Data;
		return true;
	}
	return false;
}

// 0x00612160
void HashTable::KillAll()
{
	for (HashTable *table = First; table; table = table->Next)
		table->Kill();
}

// 0x006124D0
void *HashTable::Access(const char *name)
{
	if (!Table)
		return 0;
	int hash = Hash(name);
	for (HashEntry *entry = Table[hash]; entry; entry = entry->Next)
		if (!strcmp(entry->Name, name))
			return entry->Data;
	return 0;
}

// 0x006126E0
HashTable::~HashTable()
{
	HashTable **link = &First;
	while (*link && *link != this)
		link = &(*link)->Next;
	if (*link)
		*link = (*link)->Next;
	Kill();
}

// 0x00612710
void HashTable::InitCommon(int size)
{
	Kill();
	Size = ComputePrime(size < 100 ? 100 : size);
	Count = 0;
	if (!NoHeapSwitch)
		EnterStringHeap();
	delete[] Table;
	if (!NoHeapSwitch)
		LeaveStringHeap();
	Table = 0;
}

// 0x00612880
HashTable::HashTable(int size, bool fixed, int stringSize, bool addToList, bool noHeapSwitch)
{
	NoHeapSwitch = noHeapSwitch;
	Table = 0;
	if (fixed) {
		InitFixed(size, stringSize);
	} else {
		Fixed = false;
		InitCommon(size);
	}
	Next = 0;
	if (addToList)
		AddToList();
}
