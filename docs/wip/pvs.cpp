// 10 variants: only the registers of p and of the length of a run (eax and ecx) are swapped
// 0x005237B0
float mcPVS::GetCellData(int x, int z, const unsigned short *&data) const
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
		data = (const unsigned short *)p;
		return 9999.0f;
	}
	float height = *(const float *)p;
	p += sizeof(float);
	data = (const unsigned short *)p;
	return height;
}

// 7 variants: all statements are there, in the order of the exe (1,584 bytes, retail 1,616). Retail keeps the count of the indices in the stack slot of
// position, indices itself in ebp (ours adds 0x25C8 to each access) and the length of a run in memory; frame 0x28, ours 0x2C.
// 0x00524060
void mcPVS::UpdateCameraPosition(int view, const Vector3 &position)
{
	bool isEmpty = !Unknown0005;
	if (!Loaded)
		return;
	if (!LEVEL->IsInside(position))
		return;
	int x, z;
	LEVEL->GetCell(position, x, z);
	CameraX[view] = x;
	CameraZ[view] = z;
	const unsigned short *data;
	float height = GetCellData(x, z, data);
	if ((height + Unknown0008 < position.y && Unknown000C) || !Unknown0005)
		data = 0;
	const unsigned short *models = data;
	ClearView(view);
	if (!models) {
		isEmpty = true;
	} else {
		int numCityModels = *models++;
		int numInstModels = *models++;
		const unsigned short *extra = 0;
		const unsigned short *extraModels;
		int numExtraCityModels = 0;
		int numExtraInstModels = 0;
		if (numCityModels & 0x8000) {
			numCityModels &= 0x7fff;
			GetCellData(x - 1, z, extra);
			if (extra) {
				extraModels = extra;
				numExtraCityModels = *extraModels++;
				numExtraInstModels = *extraModels++;
			}
		}
		if (!numCityModels && !numInstModels && !numExtraCityModels && !numExtraInstModels) {
			isEmpty = true;
		} else {
			// The upper half of the array holds the numbers of the models for now.
			unsigned short *indices = (unsigned short *)&VisibleInstModels[view][MAX_ACTIVE_INST_MODELS / 2];
			int count = 0;
			for (; numCityModels; numCityModels--) {
				unsigned short index = *models++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					indices[count++] = index++;
				} while (run--);
			}
			int i = 0;
			int sorted = count;
			for (; numExtraCityModels; numExtraCityModels--) {
				unsigned short index = *extraModels++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					while (i < sorted && indices[i] < index)
						i++;
					if (i >= sorted || indices[i] != index)
						indices[count++] = index;
					else
						indices[i++] = 0xffff;
					index++;
				} while (run--);
			}
			if (count > MAX_ACTIVE_CITY_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_CITY_MODELS from %d to at least %d\n", MAX_ACTIVE_CITY_MODELS, count);
			for (i = 0; i < count; i++) {
				unsigned short index = indices[i];
				if (index != 0xffff) {
					mcCityModel *model = CityModels[index];
					int visibility = model->GetVisibility(100.0f);
					if (visibility) {
						if (visibility & mcCullable::VISIBLE) {
							VisibleCityModels[view][NumCityModels[view]] = model;
							NumCityModels[view]++;
						}
						if (visibility & mcCullable::NEAR_CAMERA) {
							if (NumReflectionCityModels[view] < MAX_REFLECTION_CITY_MODELS) {
								ReflectionCityModels[view][NumReflectionCityModels[view]] = model;
								NumReflectionCityModels[view]++;
							}
						}
					}
				}
			}

			count = 0;
			for (; numInstModels; numInstModels--) {
				unsigned short index = *models++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					indices[count++] = index++;
				} while (run--);
			}
			i = 0;
			sorted = count;
			for (; numExtraInstModels; numExtraInstModels--) {
				unsigned short index = *extraModels++;
				unsigned short run = index >> 14;
				index &= 0x3fff;
				do {
					while (i < sorted && indices[i] < index)
						i++;
					if (i >= sorted || indices[i] != index)
						indices[count++] = index;
					else
						indices[i++] = 0xffff;
					index++;
				} while (run--);
			}
			if (count > MAX_ACTIVE_INST_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_INST_MODELS from %d to at least %d\n", MAX_ACTIVE_INST_MODELS, count);
			mcInstCityModel **visible = VisibleInstModels[view];
			mcInstCityModel **reflection = ReflectionInstModels[view];
			for (i = 0; i < count; i++) {
				unsigned short index = indices[i];
				if (index != 0xffff) {
					mcInstCityModel *model = InstModels[index];
					if (!model) {
						Errorf("mcPVS::UpdateCameraPosition - NULL model");
					} else {
						int visibility = model->GetVisibility(100.0f);
						if (visibility) {
							if (visibility & mcCullable::VISIBLE)
								*visible++ = model;
							if (visibility & mcCullable::NEAR_CAMERA) {
								if (NumReflectionInstModels[view] < MAX_ACTIVE_REFLECTION_INST_MODELS) {
									NumReflectionInstModels[view]++;
									*reflection++ = model;
								}
							}
						}
					}
				}
			}
			NumInstModels[view] = visible - VisibleInstModels[view];
			if (NumReflectionInstModels[view] > MAX_ACTIVE_REFLECTION_INST_MODELS)
				Quitf("pvs.h : Increase MAX_ACTIVE_REFLECTION_INST_MODELS from %d to atleast %d\n", MAX_ACTIVE_REFLECTION_INST_MODELS, NumReflectionInstModels[view]);
		}
	}

	if (isEmpty) {
		MakeRows(view, DrawDistances[view]);
		AddCells(view, x, z);
		float milliseconds = datTimeManager::GetSeconds() * 1000.0f;
		if (milliseconds > Unknown0024) {
			SlowFrames[view]++;
			if (SlowFrames[view] > 4) {
				DrawDistances[view] -= Unknown0028;
				if (DrawDistances[view] < MinDrawDistance)
					DrawDistances[view] = MinDrawDistance;
				MakeRows(view, DrawDistances[view]);
			}
		} else if (milliseconds < Unknown0020) {
			if (SlowFrames[view])
				SlowFrames[view]--;
			if (!SlowFrames[view]) {
				SlowFrames[view] = 10;
				DrawDistances[view] += Unknown002C;
				if (DrawDistances[view] > MaxDrawDistance)
					DrawDistances[view] = MaxDrawDistance;
				MakeRows(view, DrawDistances[view]);
			}
		}
	} else {
		SlowFrames[view] = 0;
		DrawDistances[view] = Lerp(SpeedFactors[view], MaxDrawDistance, MinDrawDistance);
	}
	Unknown0007[view] = isEmpty;
}
