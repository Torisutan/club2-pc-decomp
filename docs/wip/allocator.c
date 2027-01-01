// Functions of src/age/memory/allocator.c that are not exact yet.

// One address has its two registers in the other order in the second step of the unrolled loop.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x00575F30
void memMemoryAllocator::GetStats(memMemStats *stats, bool display)
{
	static const unsigned char padding[16] = { 0, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1 };
	int used[MemoryBucketCount];
	int total[MemoryBucketCount];

	memset(stats, 0, sizeof(*stats));
	memset(used, 0, sizeof(used));
	memset(total, 0, sizeof(total));

	for (char *block = GetFirstBlock(); block < GetEnd(); block = GetNextBlock(block)) {
		node *n = GetNode(block);
		stats->Blocks++;
		stats->Overhead += padding[n->Size & 15] + sizeof(node);
		if (n->IsFree()) {
			stats->FreeBlocks++;
			stats->FreeBytes += n->Size;
		} else {
			stats->UsedBlocks++;
			stats->UsedBytes += n->Size;
			used[n->MemoryBucket & 15] += n->Size;
			total[n->MemoryBucket & 15] += n->Size + padding[n->Size & 15] + sizeof(node);
		}
	}

	if (display) {
		Displayf("[R]=Reclaimable memory; [O]=Overhead for recl.memory; [NR]=Non-reclaimable");
		int reclaimable = 0;
		int overhead = 0;
		int notReclaimable = 0;
		int all = 0;
		for (int i = 0; i < 12; i++) {
			if (used[i] || NotReclaimable[i]) {
				reclaimable += used[i];
				overhead += total[i] - used[i];
				notReclaimable += NotReclaimable[i];
				all += total[i] + NotReclaimable[i];
			}
		}
		Displayf("Total Used:   %u[R] + %u[O] + %u[NR] = %u", reclaimable, overhead, notReclaimable, all);
		Displayf("Total Free:   %u internal + %u free after top = %u total free", stats->FreeBytes, HeapSize - HeapOffset, HeapSize - HeapOffset + stats->FreeBytes);
	}
}

// The index of data[i] has its two registers in the other order, and there is one stack slot less.
// Writes the first 32 bytes of a block to the log.
// Round 7 (6 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8 (4 variants, 10 in all: limit): retail uses the parameter itself as the moving pointer; 4 lines now, only the index differs (retail [ebx + esi], ours [esi + ebx]). Not tried: const char *data as the parameter in allocator.h (both callers pass a char *), with (unsigned char)data[i].
// Round 9: const char * and const unsigned char * as the parameter in allocator.h, i[data], locals of the pointer: no change, or 18 lines. Nothing left to try.
// 0x00576690
void memMemoryAllocator::DumpBlock(const void *block, int size)
{
	for (int row = 0; row < 4 && size > 0; row++, block = (const char *)block + 8) {
		int i;
		int left = size;
		Printf("     ");
		for (i = 0; i < 8 && left > 0; i++, left--)
			Printf(" %02x", ((const unsigned char *)block)[i]);
		for (; i < 8; i++)
			Printf("   ");
		Printf("    ");
		left = size;
		for (i = 0; i < 8 && left > 0; i++, left--) {
			int ch = ((const unsigned char *)block)[i];
			Printf("%c", ch < ' ' || ch >= 127 ? '.' : ch);
		}
		size -= 8;
		Printf("\n");
	}
}

// Same instructions, other registers (157 lines, 21 masked): retail has this in ebx and block in edi, ours the other way round, so that the
// pushes differ. Round 8 (10 variants): SourceFile and SourceLine not static, and block set before MemoryBucket, were right (179 to 157).
// One n for both branches, GetEnd for the heap top, HeapOffset + Heap in GetEnd, guard moved to the last word: no change; a variable for the next block: 150, 34. 10 variants: limit.
// Inline asm: the original reads ebp to find the caller for the guard words.
// 0x00576B40
void *memMemoryAllocator::Allocate(unsigned int size, bool isArray, const char *file, int line)
{
	if (LockCount)
		BlockError();

	if (++AllocCount == BreakAllocId) {
		Displayf("Break on -allocid=%d", AllocCount);
		DEBUG_BREAK();
	}
	if (!AllocCount)
		Warningf("Wow, just did about four billion allocations... (wrapped %d time(s))", ++AllocCountWraps);

	if (!size)
		return 0;

	memSmallocator *smallocator = GetSmallocator(size);
	if (smallocator)
		return smallocator->Allocate(this);

	if (CheckAlloc)
		size += GuardSize;

	unsigned int aligned = node::Align(size);
	char *block;
	if (UseNodes) {
		unsigned int bucket = GetBucket(aligned);
		freenode *n;
		for (n = Buckets[bucket]; n; n = n->NextFree)
			if ((n->Size == aligned || n->Size > aligned + sizeof(node)) && n >= LowWater)
				break;
		if (bucket == 3)
			bucket = 4;
		while (!n && bucket < BucketCount - 1) {
			bucket++;
			for (n = Buckets[bucket]; n; n = n->NextFree)
				if (n->Size > aligned + sizeof(node) && n >= LowWater)
					break;
		}

		if (n) {
			int left = n->Size - aligned - sizeof(node);
			Unlink(n);
			n->Size = size;
			n->IsUsed = true;
			n->Links |= isArray << 1;
			if (SourceFile)
				n->SetSource(SourceFile, SourceLine & ~node::Flags);
			else
				n->SetSource(file, line & ~node::Flags);
			if (left > 0) {
				freenode *rest = (freenode *)n->GetNext();
				rest->Size = left;
				rest->Links = (unsigned int)n;
				if (rest->GetNext() < (node *)GetEnd())
					rest->GetNext()->SetPrev(rest);
				Link(rest);
				if (Last == n)
					Last = rest;
			}
			if (FillAllocations)
				FillMemory(n->GetData(), size);
			block = n->GetData();
			n->MemoryBucket = CurrentHeap;
		} else {
			block = (char *)((unsigned int)(Heap + HeapOffset + 31) & ~15);
			HeapOffset += aligned + sizeof(node);
			node *n = GetNode(block);
			n->Links = isArray << 1 | 1;
			n->SetPrev(Last);
			n->Size = size;
			if (SourceFile)
				n->SetSource(SourceFile, SourceLine & ~node::Flags);
			else
				n->SetSource(file, line & ~node::Flags);
			Last = n;
			if (HeapOffset > HeapSize)
				Quitf("Heap overrun (%d bytes requested)", size);
			if (FillAllocations)
				FillMemory(n->GetData(), size);
			n->MemoryBucket = CurrentHeap;
		}
	} else {
		block = Heap + HeapOffset;
		HeapOffset += aligned;
		if (HeapOffset > HeapSize)
			Quitf("Heap overrun (%d bytes requested)", size);
		if (FillAllocations)
			FillMemory(block, size);
	}

	if (CheckAlloc) {
		unsigned int *guard = (unsigned int *)block;
		unsigned int **frame;
		__asm mov frame, ebp
		block += sizeof(node);
		guard[0] = (*frame)[1];
		guard[1] = LowerGuard;
		*(unsigned int *)((char *)guard + size - 4) = UpperGuard;
	}
	return block;
}

// Heap and HeapOffset are loaded in the other order before the last two checks.
// Round 7 (6 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8 (4 variants, 10 in all: limit): HeapOffset + Heap in GetEnd and the comparisons turned round change nothing; a variable for the end is worse (32).
// 0x00576E90
void memMemoryAllocator::Free(void *block, bool isArray)
{
	if (LockCount)
		BlockError();
	if (!block)
		return;
	if (Small8.Free(block, this) || Small12.Free(block, this) || Small16.Free(block, this)
		|| Small32.Free(block, this) || Small48.Free(block, this) || Small64.Free(block, this))
		return;
	if (!Initialized)
		return;

	if (CheckAlloc) {
		block = (char *)block - sizeof(node);
		if (((unsigned int *)block)[1] != LowerGuard || memcmp((char *)block + GetNode(block)->Size - 4, &UpperGuard, sizeof(UpperGuard)))
			SanityCheck();
	}
	if (!Initialized || !UseNodes)
		return;

	freenode *n = (freenode *)GetNode(block);
	if (n != (node *)Heap && n->GetPrev()->GetNext() != n)
		Errorf("Free(%p) - Prev node no longer points back to us", block);
	node *next = n->GetNext();
	if (next != (node *)GetEnd() && next->GetPrev() != n)
		Errorf("Free(%p) - Next node no longer points back to us", block);

	n->IsUsed = false;
	n->Size = node::Align(n->Size);
	if (!UseNodes)
		return;

	freenode *prev = (freenode *)n->GetPrev();
	if (prev && prev->IsFree()) {
		Unlink(prev);
		prev->Size = node::Align(n->Size) + ((char *)n - (char *)prev);
		if (Last == n)
			Last = prev;
		n = prev;
		n->GetNext()->SetPrev(n);
	}

	freenode *after = (freenode *)n->GetNext();
	if (after < (node *)GetEnd() && after->IsFree()) {
		Unlink(after);
		n->Size = node::Align(after->Size) + ((char *)after - (char *)n);
		n->GetNext()->SetPrev(n);
		if (Last == after)
			Last = n;
	} else if (after == (node *)GetEnd()) {
		Last = n->GetPrev();
		HeapOffset = (char *)n - Heap;
		return;
	}
	Link(n);
}
