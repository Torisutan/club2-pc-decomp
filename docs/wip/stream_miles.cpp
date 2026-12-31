// Two functions of src/age/agesnd/stream_miles.cpp. Paste them there to compile them; the datPager callback and the tables are in that file.
// ReadNext: the same code, but retail keeps the offset in ebp and the page in eax, ours in eax and ecx.
// Start: the size and the calls agree. Retail works out nAvgBytesPerSec before it stores the other members of the format, ours after nChannels.
#include "agesnd/stream_miles.h"

// 0x005DB0F0
void milesStream::ReadNext(bool first)
{
	int offset = Offset;
	int page = (offset >> datPager::PageShift) + (first ? 0 : 1);
	int pageCount = first ? sizeof(ReadBuffer) >> datPager::PageShift : ChunkSize >> datPager::PageShift;

	if (LastRead && Status == STREAM_PLAYING_LOOPED)
		ReadSkip = offset - (offset & ~(HeaderSize - 1));
	else
		ReadSkip = 0;
	if (page + pageCount >= Pager.PageCount) {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, Pager.PageCount - page, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = Size - Offset;
		LastRead = true;
	}
	else {
		if (!FUN_006166b0(ReadBuffer, &Pager, page, pageCount, &ReadCallback, (int)this))
			Errorf("AgeSnd: Stream: datPager error!\n");
		ReadCount = pageCount << datPager::PageShift;
		LastRead = false;
	}
	ReadCount -= ReadSkip;
	Offset += ReadCount;
	if (first)
		Offset -= HeaderSize;
	if (Offset == Size)
		Offset = LoopStart;
}

// 0x005DB8A0
void milesStream::Start()
{
	if (Status == STREAM_STOPPED) {
		HeaderPending = false;
		return;
	}
	const FileHeader *header = (FileHeader *)ReadBuffer;
	if (header->Magic != 'AMTS') {
		Errorf("Bad magic number. Not a Rockstar, San Diego stream file?\n");
		return;
	}
	if (header->Rate != 24000 && header->Rate != 48000) {
		Errorf("Currently, only 24kHz and 48kHz streams are supported -- not %d Hz :)", header->Rate);
		return;
	}
	Size = header->Size;
	Unknown30820 = header->Unknown1C;
	Format = header->Format;
	LoopState[0] = header->LoopState[0];
	LoopState[1] = header->LoopState[1];
	if (header->Looped)
		LoopStart = header->LoopStart;
	else
		LoopStart = 0;

	WAVEFORMATEX format;
	format.wFormatTag = WAVE_FORMAT_PCM;
	format.nChannels = header->ChannelCount;
	format.nSamplesPerSec = header->Rate;
	format.nAvgBytesPerSec = header->Rate * header->ChannelCount * 2;
	format.nBlockAlign = format.nChannels * 2;
	format.wBitsPerSample = 16;
	format.cbSize = 0;

	// What made the buffer from this is gone.
	DSBUFFERDESC description;
	memset(&description, 0, sizeof(description));
	description.dwSize = sizeof(description);
	description.lpwfxFormat = &format;

	HalfSize = (ReadSize >> (2 - format.nChannels)) / (48000 / format.nSamplesPerSec);
	if (Size <= ReadSize)
		InMemory = true;
	else
		InMemory = false;
	SetVolume(Volume);
	if (InMemory) {
		if (Format == MONO_ADPCM || Format == STEREO_ADPCM) {
			ChunkSize = Size;
			DecodeHalf(2, Format - MONO_ADPCM, ReadBuffer + HeaderSize, milesRingBuffer::NoEnd);
		}
		else
			CopyHalf(2, ReadBuffer + HeaderSize);
		Buffer->Play(0, 0, Status == STREAM_PLAYING_LOOPED ? DSBPLAY_LOOPING : 0);
		return;
	}
	if (Format == MONO_ADPCM || Format == STEREO_ADPCM) {
		ChunkSize = HalfSize / 4;
		State[0].Step = 0;
		State[0].Sample = 0;
		State[1].Step = 0;
		State[1].Sample = 0;
	}
	else
		ChunkSize = HalfSize;
	ReadCount = 0;
	ReadSkip = 0;
	Half = 0;
	LastRead = false;
	Ring.Write(ReadBuffer + HeaderSize, ReadSize, false);
	for (int i = 0; i < 2; i++) {
		if (Ring.GetCount() >= ChunkSize) {
			Ring.Read(Data, ChunkSize, 0);
			FillHalf(Half, milesRingBuffer::NoEnd);
			Half = !Half;
		}
	}
	ReadNext(false);
	EndCount = 0;
	SetVolume(Volume);
	SetPan(Pan + 64);
}
