// 10 variants: only lea ecx,[eax+ebx+0x1c] (retail) against [ebx+eax+0x1c]
// 0x005212D0
void mcPropModel::InitLights()
{
	NumLights = ((mcPropModelType *)Type)->Data->GetNumLights();
	if (NumLights) {
#line 454
		Lights = NEW mcLight *[NumLights];
		memset(Lights, 0, NumLights * sizeof(*Lights));
		for (int i = 0; i < NumLights; i++) {
			mcPropData *data = ((mcPropModelType *)Type)->Data;
			Lights[i] = LEVEL->AddLight(*Matrix, &data->Lights[i]);
		}
	}
}

// 10 variants: for the last parameter of mcLight::Draw retail has not dl; shr dl,1, ours shr; not
// 0x00521840
void mcPropModelType::Draw(const mcPropModel *prop, int pass)
{
	float brightness = 1.0f;
	if (prop->Flags & mcPropModel::FLAG_FLASHING) {
		const Matrix34 *matrix = prop->Matrix;
		brightness = cosf((matrix->d.z + matrix->d.x) * 7.64454f + (matrix->c.z + 12.0f) * datTimeManager::GetElapsedTime());
	}
	if (pass == mcCullableManager::PASS_ENVMAP) {
		gfxRenderState::SetWorld(*prop->Matrix);
		int lod = prop->Lod;
		if (Data->Models[lod]) {
			if (prop->Flags & mcPropModel::FLAG_ANIM_TEXTURE) {
				gfxRenderState::SetTexTransform(0, 3, true, 0, 0);
				Matrix44 matrix;
				matrix.Identity();
				matrix.c.y = fmodf(datTimeManager::GetElapsedTime(), 1.0f);
				gfxRenderState::SetAlphaRef(0);
				gfxRenderState::SetTexMatrix(0, matrix);
			}
			gfxModel *model = Data->Models[lod];
			if (model->BoneCount < 1)
				model->Draw(model->Shaders, 0);
			else
				model->Draw(prop->Matrix, model->Shaders, 0);
			if (prop->Flags & mcPropModel::FLAG_ANIM_TEXTURE) {
				Matrix44 matrix;
				matrix.Identity();
				gfxRenderState::SetTexMatrix(0, matrix);
				gfxRenderState::SetTexTransform(0, 0, false, 0, 0);
			}
		}
	} else if (Data->NumLights && pass == 0x40) {
		if (brightness > 0.0f) {
			for (int i = 0; i < Data->NumLights; i++) {
				gfxRenderState::SetWorld(M34_IDENTITY);
				prop->Lights[i]->Draw(brightness, !(prop->Flags & mcPropModel::FLAG_FAR));
			}
		}
	} else if (Data->NumLights && pass == mcCullableManager::PASS_REFLECTION) {
		gfxRenderState::SetWorld(M34_IDENTITY);
		if (brightness > 0.0f) {
			for (int i = 0; i < Data->NumLights; i++)
				prop->Lights[i]->DrawReflection(prop->Matrix->d.y, brightness);
		}
	}
}
