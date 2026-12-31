// Functions of src/age/gfx/model.c that are not exact yet.

// 4 lines differ: retail tests and passes the new object in esi before the constructor call, ours in eax. That is the code for a class with
// an inline constructor that calls 0x005F2520 as its base, but nothing else hints at one. 10 variants (place of the loader, reference,
// other forms of the condition).
// 0x005F3CB0
gfxModel *CreateModel(const char *dir, const char *name, unsigned int flags, unsigned int fvf)
{
#line 1255
	gfxModel *model = NEW gfxModel;
	gfxShaderLoader loader;
	if (model->Load(dir, name, flags, fvf, &loader))
		return model;
	delete model;
	return 0;
}
