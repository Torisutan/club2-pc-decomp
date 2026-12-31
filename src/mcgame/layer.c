#include "mcgame/layer.h"

#include "core/output.h"
#include "data/args.h"
#include "data/asset.h"
#include "data/stream.h"
#include "memory/allocator.h"

#include <string.h>

// 0x00408FE0
mcLayer::~mcLayer()
{
}

// 0x00408FF0
bool mcLayer::IsLoaded()
{
	return Loaded;
}

// 0x00409000
void mcLayer::Load()
{
	if (LayerHeapSanity > 0) {
		Displayf("mcLayer:Load - heap sanity check");
		HeapSanityCheck();
		Displayf(" - done");
	}
	Loaded = true;
}

// 0x00409030
void mcLayer::PreLoad()
{
	HeapTop = memMemoryAllocator::GetCurrent()->GetTop();
	memMemStats stats;
	memMemoryAllocator::GetCurrent()->GetStats(&stats, false);
	FreeMemory = memMemoryAllocator::GetCurrent()->GetAvailable() + stats.FreeBytes;
	if (datArgParser::Get("lockheap")) {
		Displayf("Setting the heap water mark to 0x%08x", HeapTop);
		OldLowWater = memMemoryAllocator::GetCurrent()->GetLowWater();
		memMemoryAllocator::GetCurrent()->SetLowWater(HeapTop);
	}
}

// 0x004090B0
void mcLayer::PostUnLoad()
{
	char *top = memMemoryAllocator::GetCurrent()->GetTop();
	bool leaks = false;
	if (!datArgParser::Get("noleakcheck")) {
		if (top != HeapTop) {
			Errorf("mcLayer::PostUnLoad() - Top of Heap does not match prior to layer\n                               loading. 0x%08x vs. 0x%08x", HeapTop, top);
			memMemoryAllocator::GetCurrent()->ReportLeaks(HeapTop);
			leaks = true;
		} else {
			memMemStats stats;
			memMemoryAllocator::GetCurrent()->GetStats(&stats, false);
			int freeMemory = memMemoryAllocator::GetCurrent()->GetAvailable() + stats.FreeBytes;
			if (freeMemory < FreeMemory) {
				Errorf("mcLayer::PostUnLoad() - free memory does not match free memory prior\nto layer loading (%d v %d bytes -- %0.2fK difference)\n"
					"This may be due to the network heap initializingTry running with -lockheap if no leaks are listed",
					FreeMemory, freeMemory, (FreeMemory - freeMemory) / 1024.0f);
				leaks = true;
			}
		}
	}
	if (datArgParser::Get("lockheap")) {
		memMemoryAllocator::GetCurrent()->ReportLeaks(HeapTop);
		memMemoryAllocator::GetCurrent()->SetLowWater(OldLowWater);
	}
	if (leaks && (datArgParser::Get("assertOnLeak") || (datArgParser::Get("assertOnLeakNotFE") && strcmp(GetName(), "frontend"))))
		Quitf("mcLayer::PostUnLoad() - Heap Memory Leaks detected");
}

// 0x004091E0
void mcLayer::Unload()
{
	Loaded = false;
	if (LayerHeapSanity > 0) {
		Displayf("mcLayer:Unload - heap sanity check");
		HeapSanityCheck();
		Displayf(" - done");
	}
}

// 0x00409210
void mcLayer::Reload()
{
	Errorf("mcLayer::Reload() - not implemented");
}

// 0x00409460
void mcLayer::LogResourceForShiplist(const char *name)
{
	Stream *stream = ASSETP->Open(name, "rsc", false, true);
	if (!stream)
		Warningf("mcLayer::LogResourceForShiplist(%s.rsc) failed", name);
	else
		stream->Close();
	stream = ASSETP->Open(name, "rnt", false, true);
	if (!stream)
		Warningf("mcLayer::LogResourceForShiplist(%s.rnt) failed", name);
	else
		stream->Close();
}

// 0x004094D0
mcLayer::mcLayer()
{
	Loaded = false;
}
