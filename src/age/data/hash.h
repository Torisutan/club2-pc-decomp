#ifndef DATA_HASH_H
#define DATA_HASH_H

struct HashEntry {
	char *Name;
	void *Data;
	HashEntry *Next;

	HashEntry() { Name = 0; }
	~HashEntry() { delete[] Name; }
};

struct HashPosition {
	int Index;
	char *Name;
	void *Data;
};

class HashTable {
public:
	HashTable(int size, bool fixed, int stringSize, bool addToList, bool noHeapSwitch);
	~HashTable();

	void MakePermanent();
	bool GetFirstEntry(HashPosition &position);
	bool GetNextEntry(HashPosition &position);
	void Kill();
	bool Insert(const char *name, void *data);
	void *Access(const char *name);
	bool Access(const char *name, const void **data);

	static void KillAll();

private:
	void AddToList();
	int Hash(const char *name);
	int ComputePrime(int size);
	HashEntry *GetEntry(int index);
	void InitCommon(int size);
	void InitFixed(int size, int stringSize);

	short StringSize;
	bool Fixed;
	bool NoHeapSwitch;
	HashEntry *FixedEntries;
	int Size;
	int Count;
	HashEntry **Table;
	HashTable *Next;

	static HashTable *First;
};

#endif
