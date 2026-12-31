#include "allocator.h"
#include "core/new.h"
#include "core/output.h"
#include "data/args.h"
#include "data/memory.h"
#include "data/stack.h"
#include "data/stream.h"
#include <stdio.h>
#include <string.h>

static const unsigned int LowerGuard = 0x55555555;
static const unsigned int UpperGuard = 0xAAAAAAAA;

memMemoryAllocator *memMemoryAllocator::First;
memMemoryAllocator *memMemoryAllocator::Current;

// The original has these breakpoints.
#define DEBUG_BREAK() __asm int 3

extern int CurrentHeap;

static const char *SourceFile;
static int AllocCount;
static int BreakAllocId;
static int SourceLine;
static bool UseAllocIds;
static int AllocCountWraps;
static void *WatchList[32];
static bool ShowLeaks = true;

// 0x00575B10
void memMemoryAllocator::node::SetSource(const char *file, int line)
{
	Line = line;
	if (UseAllocIds)
		AllocId = AllocCount;
	else
		File = file;
}

// 0x00575B40
void memMemoryAllocator::DisableSmallocator()
{
	Warningf("Disabling smallocator");
	NoSmallocator = true;
}

// 0x00575B60
memMemoryAllocator *memMemoryAllocator::FindHeap(void *block)
{
	for (memMemoryAllocator *heap = First; heap; heap = heap->Next)
		if (block >= heap->Heap && block < heap->Heap + heap->HeapSize)
			return heap;
	Abortf("memMemoryAllocator::FindHeap failed on ptr %x", block);
	return 0;
}

// 0x00575BA0
memMemoryAllocator::~memMemoryAllocator()
{
	memMemoryAllocator **link = &First;
	while (*link != this)
		link = &(*link)->Next;
	*link = Next;
	Heap = 0;
}

// 0x00575BD0
void memMemoryAllocator::Init(void *heap, unsigned int size, bool useNodes, bool checkAlloc)
{
	Heap = (char *)heap;
	Unknown14 = 0;
	Small8.Clear();
	Small12.Clear();
	Small16.Clear();
	Small32.Clear();
	Small48.Clear();
	Small64.Clear();
	if (datArgParser::Get("allocid")) {
		UseAllocIds = true;
		datArgParser::Get("allocid", 0, BreakAllocId);
	}
	HeapSize = size;
	HeapOffset = 0;
	Initialized = true;
	UseNodes = useNodes;
	CheckAlloc = checkAlloc;
	NoSmallocator = false;
	Last = 0;
	if (useNodes)
		memset(Buckets, 0, sizeof(Buckets));
	memset(NotReclaimable, 0, sizeof(NotReclaimable));
}

// 0x00575C80
void memMemoryAllocator::Kill()
{
	Heap = 0;
	Initialized = false;
}

// Writes the memory around a block to the log if something is wrong with it.
// 0x00575CC0
static int HeapAssert(int condition, const unsigned char *block, const char *what, unsigned int caller)
{
	if (!condition) {
		char name[128];
		datStack::LookupAddress(name, caller);
		Errorf("Heap node @ 0x%08x: %s (allocated by %s).", block, what, name);

		const unsigned char *data = block - 64;
		int left = 144;
		do {
			char text[128];
			int isBlock = left == 80;
			text[0] = 0;
			for (int i = 0; i < 16; i++)
				sprintf(text + i * 3, "%02x ", data[i]);
			for (int j = 0; j < 16; j++)
				text[48 + j] = data[j] < ' ' || data[j] >= 127 ? '.' : data[j];
			text[64] = 0;
			Displayf(isBlock ? "[%08x]: %s" : " %08x : %s", data, text);
			left -= 16;
			data += 16;
		} while (left);
		return 1;
	}
	return 0;
}

// 0x00575E50
void memMemoryAllocator::Unlink(freenode *n)
{
	int bucket = GetBucket(n->Size);
	if (n->PrevFree)
		n->PrevFree->NextFree = n->NextFree;
	else
		Buckets[bucket] = n->NextFree;
	if (n->NextFree)
		n->NextFree->PrevFree = n->PrevFree;
	n->NextFree = 0;
	n->PrevFree = 0;
}

// 0x00575EB0
void memMemoryAllocator::Link(freenode *n)
{
	int bucket = GetBucket(node::Align(n->Size));
	n->PrevFree = 0;
	n->NextFree = Buckets[bucket];
	if (Buckets[bucket])
		Buckets[bucket]->PrevFree = n;
	Buckets[bucket] = n;
}

// 0x00575F00
void memMemoryAllocator::BlockError()
{
	int lockCount = LockCount;
	LockCount = 0;
	Warningf("Memory allocated or freed while locked!");
	datStack::Traceback(16, 0);
	LockCount = lockCount;
}

// 0x00576160
int memMemoryAllocator::GetUsed(int bucket)
{
	static const unsigned char padding[16] = { 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
	memMemStats stats;
	int used[MemoryBucketCount];
	int total[MemoryBucketCount];

	memset(&stats, 0, sizeof(stats));
	memset(used, 0, sizeof(used));
	memset(total, 0, sizeof(total));

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		stats.Blocks++;
		stats.Overhead += padding[n->Size & 15] + sizeof(node);
		if (n->IsFree()) {
			stats.FreeBlocks++;
			stats.FreeBytes += n->Size;
		} else {
			stats.UsedBlocks++;
			stats.UsedBytes += n->Size;
			used[n->MemoryBucket & 15] += n->Size;
			total[n->MemoryBucket & 15] += n->Size + padding[n->Size & 15] + sizeof(node);
		}
	}
	return total[bucket] + NotReclaimable[bucket];
}

// 0x00576240
void memMemoryAllocator::SanityCheck()
{
	if (!Initialized || !UseNodes)
		return;

	char *block = GetFirstBlock();
	int errors = 0;
	node *prev = 0;
	for (; block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (CheckAlloc && !n->IsFree()) {
			unsigned int *guard = (unsigned int *)block;
			unsigned int caller = guard[0];
			unsigned int lower = guard[1];
			unsigned int size = GetNode(block)->Size;
			errors |= HeapAssert(lower == LowerGuard, (unsigned char *)guard, "Lower guard word", caller);
			errors |= HeapAssert(!memcmp(block + size - 4, &UpperGuard, sizeof(UpperGuard)), (unsigned char *)guard, "Upper guard word", guard[0]);
		}
		errors |= HeapAssert(n->GetPrev() == prev, (unsigned char *)n, "Linked list", 0);
		prev = n;
		if (n->IsFree())
			n->IsChecked = true;
	}
	if (errors)
		*(int *)0 = 0;

	for (int bucket = 3; bucket < BucketCount; bucket++)
		for (freenode *f = Buckets[bucket]; f; f = f->NextFree)
			f->IsChecked = false;

	for (char *rest = GetFirstBlock(); rest < GetEnd(); rest = GetNextBlock(rest))
		;
}

// 0x005763B0
void memMemoryAllocator::WriteSummary(const char *name)
{
	if (!Initialized || !UseNodes || UseAllocIds)
		return;

	Stream *stream = Stream::Create(name ? name : "c:\\summary.txt");
	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed) {
			if (strlen(n->File) >= 512) {
				char file[512];
				strncpy(file, n->File, sizeof(file) - 1);
				file[sizeof(file) - 1] = 0;
				fprintf(stream, "\"%s\",%d,%d,%d\n", file, n->Line & ~node::Flags, n->Size, node::Align(n->Size + sizeof(node)));
			} else {
				fprintf(stream, "\"%s\",%d,%d,%d\n", n->File, n->Line & ~node::Flags, n->Size, node::Align(n->Size + sizeof(node)));
			}
		}
	}
	stream->Close();
}

// 0x005764D0
void memMemoryAllocator::DisplayUsed(const char *title)
{
	if (Current) {
		memMemStats stats;
		Current->GetStats(&stats, false);
		int used = stats.Overhead + stats.UsedBytes;
		for (int i = 0; i < MemoryBucketCount; i++)
			used += Current->NotReclaimable[i];
		Displayf("\x1b[35mHeap MemUsed (%s): %5.3fM\x1b[0m", title, used * (1.0f / (1024 * 1024)));
	}
}

// 0x00576560
int memMemoryAllocator::GetCurrentUsed(int bucket)
{
	int used = -1;
	if (Current) {
		if (bucket != -1)
			return Current->GetUsed(bucket);
		memMemStats stats;
		Current->GetStats(&stats, false);
		used = stats.Overhead + stats.UsedBytes;
		for (int i = 0; i < MemoryBucketCount; i++)
			used += Current->NotReclaimable[i];
	}
	return used;
}

// 0x005765E0
memSmallocator *memMemoryAllocator::GetSmallocator(unsigned int size)
{
	if (!NoSmallocator) {
		if (size <= 8)
			return &Small8;
		if (size <= 12)
			return &Small12;
		if (size <= 16)
			return &Small16;
		if (size <= 32)
			return &Small32;
		if (size <= 48)
			return &Small48;
		if (size <= 64)
			return &Small64;
	}
	return 0;
}

// 0x00576650
void memMemoryAllocator::MarkAllocations()
{
	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block))
		if (GetNode(block)->IsUsed)
			GetNode(block)->Line |= node::IsOld;
}

// 0x00576770
void memMemoryAllocator::ReportLeaks()
{
	int bytes = 0;
	int count = 0;
	int reportedBytes = 0;
	int reportedCount = 0;

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed && n->File && !(n->Line & node::IsOld)) {
			if (!(n->Line & node::IsReported)) {
				if (ShowLeaks) {
					if (UseAllocIds)
						Displayf("%d bytes at 0x%08X from -allocid=%d", n->Size, block, n->AllocId);
					else
						Displayf("%d bytes at 0x%08X from %s, line %d", n->Size, block, n->File, n->Line & ~node::Flags);
					DumpBlock(block, n->Size);
				}
				n->Line |= node::IsReported;
			} else {
				reportedBytes += n->Size;
				reportedCount++;
			}
			bytes += n->Size;
			count++;
		}
	}

	if (reportedCount) {
		Displayf("Bytes leaked: %d (%d previously reported)", bytes, reportedBytes);
		Displayf("Number of leaks: %d (%d previously reported)", count, reportedCount);
	} else {
		Displayf("Bytes leaked: %d", bytes);
		Displayf("Number of leaks: %d", count);
	}
}

// 0x005768B0
void memMemoryAllocator::ReportLeaks(const void *start)
{
	int bytes = 0;
	int count = 0;
	int reportedBytes = 0;
	int reportedCount = 0;

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		if (n->IsUsed && block >= start) {
			if (!(n->Line & node::IsReported)) {
				if (UseAllocIds)
					Displayf("-allocid=%d leaked %d bytes at 0x%08X", n->AllocId, n->Size, block);
				else if (n->File)
					Displayf("%s(%d): leaked %d bytes at 0x%08X", n->File, n->Line & ~node::Flags, n->Size, block);
				else
					Displayf("%d bytes leaked at 0x%08X", n->Size, block);
				DumpBlock(block, n->Size);
				n->Line |= node::IsReported;
			} else {
				reportedBytes += n->Size;
				reportedCount++;
			}
			bytes += n->Size;
			count++;
		}
	}

	if (reportedCount) {
		Displayf("Bytes leaked: %d (%d previously reported)", bytes, reportedBytes);
		Displayf("Number of leaks: %d (%d previously reported)", count, reportedCount);
	} else {
		Displayf("Bytes leaked: %d", bytes);
		Displayf("Number of leaks: %d", count);
	}
}

// 0x005769F0
void memMemoryAllocator::MarkCurrentAllocations()
{
	Current->MarkAllocations();
}

// 0x00576A00
void memMemoryAllocator::ReportCurrentLeaks()
{
	Current->ReportLeaks();
}

// 0x00576A10
memMemoryAllocator::memMemoryAllocator() : Heap(0), HeapSize(0), LockCount(0), LowWater(0),
	Small8(8), Small12(12), Small16(16), Small32(32), Small48(48), Small64(64)
{
	Next = First;
	First = this;
	if (datDisplayUsed != DisplayUsed)
		datDisplayUsed = DisplayUsed;
	if (datGetUsed != GetCurrentUsed)
		datGetUsed = GetCurrentUsed;
	if (datMarkAllocations != MarkCurrentAllocations)
		datMarkAllocations = MarkCurrentAllocations;
	if (datReportLeaks != ReportCurrentLeaks)
		datReportLeaks = ReportCurrentLeaks;
}

// 0x005770D0
void *memMemoryAllocator::Reallocate(void *block, unsigned int size)
{
	void *result = Allocate(size, false, 0, 0);
	if (block && result) {
		if (NoSmallocator)
			memcpy(result, block, GetNode(block)->Size);
		else
			memcpy(result, block, size);
		Free(block, false);
	}
	return result;
}

// 0x00577130
bool memSmallocator::Free(void *block, memMemoryAllocator *heap)
{
	Chunk **link = &First;
	Chunk *chunk = First;
	while (chunk) {
		if (block >= chunk->GetBlocks() && block < chunk->GetBlocks() + ChunkSize) {
			int index = ((char *)block - chunk->GetBlocks()) / Size;
			chunk->Used[index >> 5] &= ~(1 << (index & 31));
			for (int i = 0; i < WordsPerChunk; i++) {
				if (chunk->Used[i]) {
					// Move it to the front, it has a free block now.
					if (chunk != First) {
						Chunk *next = chunk->Next;
						chunk->Next = First;
						First = chunk;
						*link = next;
					}
					return true;
				}
			}
			*link = chunk->Next;
			heap->Free(chunk, false);
			return true;
		}
		link = &chunk->Next;
		chunk = chunk->Next;
	}
	return false;
}

// 0x005771D0
void *memSmallocator::Allocate(memMemoryAllocator *heap)
{
	for (Chunk *chunk = First; chunk; chunk = chunk->Next) {
		if (chunk->GetBlocks() >= heap->GetLowWater()) {
			for (int i = 0; i < WordsPerChunk; i++) {
				if (chunk->Used[i] != 0xFFFFFFFF) {
					for (int bit = 0; bit < 32; bit++) {
						if (!(chunk->Used[i] & (1 << bit))) {
							chunk->Used[i] |= 1 << bit;
							return chunk->GetBlocks() + (i * 32 + bit) * Size;
						}
					}
				}
			}
		}
	}

#line 1096
	Chunk *chunk2 = (Chunk *)heap->Allocate(ChunkSize + sizeof(Chunk), false, "memSmallocator", __LINE__);
	chunk2->Next = First;
	chunk2->Used[0] = 1;
	for (int j = 1; j < WordsPerChunk; j++)
		chunk2->Used[j] = 0;
	First = chunk2;
	return chunk2->GetBlocks();
}

// 0x005772A0
static void *CheckWatchList(void *block)
{
	for (unsigned int i = 0; i < 32 && WatchList[i]; i++) {
		if (WatchList[i] == block) {
			Displayf("Allocation on watch list hit - 0x%08X  ", block);
			DEBUG_BREAK();
			break;
		}
	}
	return block;
}

// 0x005772D0
void *operator new(unsigned int size)
{
	if (AllocateHook)
		return AllocateHook(size, 16);
	return CheckWatchList(memMemoryAllocator::GetCurrent()->Allocate(size, false, "stlunknown", -1));
}

// 0x00577310
void *operator new(unsigned int size, const char *file, int line)
{
	if (AllocateHook)
		return AllocateHook(size, 16);
	return CheckWatchList(memMemoryAllocator::GetCurrent()->Allocate(size, false, file, line));
}

// 0x00577350
void operator delete(void *block)
{
	if (block) {
		if (FreeHook)
			FreeHook(block);
		else
			memMemoryAllocator::FindHeap(block)->Free(block, false);
	}
}

// 0x00577380
void operator delete[](void *block)
{
	if (block) {
		if (FreeHook)
			FreeHook(block);
		else
			memMemoryAllocator::FindHeap(block)->Free(block, true);
	}
}

// 0x005773B0
void HeapSanityCheck()
{
	memMemoryAllocator::GetCurrent()->SanityCheck();
}
