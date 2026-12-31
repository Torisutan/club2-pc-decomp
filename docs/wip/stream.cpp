// Stream::Read (0x00617D50): same code, but the compiler keeps the constant 0 and total in one register, retail in two.
// Belongs before Stream::Write in src/age/data/stream.cpp.
// 0x00617D50
int Stream::Read(void *data, int size)
{
	int total = 0;
	if (!CurrentBufferSize && CurrentBufferOffset && Flush() < 0)
		return -1;
	if (size > CurrentBufferSize - CurrentBufferOffset) {
		if (CurrentBufferSize != CurrentBufferOffset) {
			memcpy(data, Buffer + CurrentBufferOffset, CurrentBufferSize - CurrentBufferOffset);
			data = (char *)data + (CurrentBufferSize - CurrentBufferOffset);
			size -= CurrentBufferSize - CurrentBufferOffset;
			total = CurrentBufferSize - CurrentBufferOffset;
			CurrentBufferOffset = CurrentBufferSize;
		}
		CurrentFileOffset += CurrentBufferOffset;
		if (size >= BufferSize) {
			int count = Methods->Read(Handle, data, size);
			CurrentBufferOffset = CurrentBufferSize = 0;
			if (count < 0)
				return -1;
			CurrentFileOffset += count;
			return total + count;
		}
		CurrentBufferSize = Methods->Read(Handle, Buffer, BufferSize);
		CurrentBufferOffset = 0;
		if (CurrentBufferSize < 0) {
			CurrentBufferSize = CurrentBufferOffset = 0;
			return -1;
		}
	}
	if (size > CurrentBufferSize - CurrentBufferOffset)
		size = CurrentBufferSize - CurrentBufferOffset;
	memcpy(data, Buffer + CurrentBufferOffset, size);
	CurrentBufferOffset += size;
	return total + size;
}
