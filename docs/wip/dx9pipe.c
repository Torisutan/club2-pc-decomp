// Function of src/age/gfx/dx9pipe.c that is not exact yet.

// 14 lines differ, only the order: retail stores Windowed and loads m_ZDepth earlier. Tried: other places of the statements,
// a reference or a pointer to the struct, other forms of the conditions.
// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005EF1F0
void gfxSetPresentationParameters()
{
	gfxPipeline::m_iScreenWidth = presentationParameters.BackBufferWidth = gfxPipeline::m_iWidth = gfxAdapters->Modes[gfxCurrentMode].Width;
	gfxPipeline::m_iScreenHeight = presentationParameters.BackBufferHeight = gfxPipeline::m_iHeight = gfxAdapters->Modes[gfxCurrentMode].Height;
	presentationParameters.BackBufferFormat = gfxAdapters->Modes[gfxCurrentMode].Depth == 16 ? D3DFMT_R5G6B5 : D3DFMT_A8R8G8B8;
	presentationParameters.BackBufferCount = 1;
	presentationParameters.MultiSampleType = D3DMULTISAMPLE_NONE;
	presentationParameters.MultiSampleQuality = 0;
	presentationParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
	presentationParameters.hDeviceWindow = 0;
	presentationParameters.Windowed = inWindow != 0;
	presentationParameters.EnableAutoDepthStencil = TRUE;
	presentationParameters.AutoDepthStencilFormat = gfxPipeline::m_ZDepth == 16 ? D3DFMT_D16 : D3DFMT_D24S8;
	presentationParameters.Flags = 0;
	presentationParameters.FullScreen_RefreshRateInHz = 0;
	if (inWindow)
		presentationParameters.PresentationInterval = gfxPipeline::FrameInterval ? D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
	else {
		presentationParameters.PresentationInterval = gfxPipeline::FrameInterval;
		if (!gfxPipeline::FrameInterval)
			presentationParameters.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;
	}
}
