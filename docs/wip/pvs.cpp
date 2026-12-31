// 10 variants: only the registers of p and of the length of a run (eax and ecx) are swapped
// 0x005237B0
float mcPVS::GetCellData(int x, int z, const unsigned char *&data) const
{
	data = 0;
	int cell = GetCell(x, z);
	if (cell >= LEVEL->NumCells)
		return -9999.0f;
	const unsigned char *p = CellData[cell];
	if (!p)
		return -9999.0f;
	if (!HasHeights) {
		unsigned char count = *p++;
		while (count) {
			int length = *p;
			p += 3;
			count -= length & 0x7f;
		}
		if ((int)p & 1)
			p++;
		data = p;
		return 9999.0f;
	}
	float height = *(const float *)p;
	p += sizeof(float);
	data = p;
	return height;
}
