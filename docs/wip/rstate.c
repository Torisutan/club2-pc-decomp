// Functions of src/age/gfx/rstate.c that are not exact yet.

// 2 lines differ: retail loads the address of sm_FullComposite earlier.
// The two arms of the condition do the same, as in retail. They may have called functions that LINK merged, or that differ on the PS2:
// gfxCallFrameCallbacks is false while the loading screen has a thread of its own. Such code does not belong in src before that is known.
// Round 7 (5 variants): Two equal arms; only the load of sm_FullComposite differs.
// 0x005EDB90
void gfxRenderState::Regenerate()
{
	gfxViewport *viewport = gfxPipeline::m_Viewport;
	m_Touched = false;
	const Matrix44 &composite = gfxCallFrameCallbacks ? sm_Composite.Dot(viewport->m_Projection, sm_Modelview.Dot(sm_View, sm_World))
		: sm_Composite.Dot(viewport->m_Projection, sm_Modelview.Dot(sm_View, sm_World));
	sm_FullComposite.Dot(viewport->Screen, composite);
	sm_CompositeTranspose.Set(sm_Composite);
	sm_CompositeTranspose.Transpose();
}

// 14 lines differ: retail makes the green byte with movzx reg, ah and compares the cache with color in memory.
// (BYTE)((WORD)color >> 8) gives the movzx, but then the compare loads the cache first.
// Round 7 (8 variants): Retail takes the green byte with movzx edx, ah and compares the cached value in memory. With & 0xFF00 before
// the shift 14 lines.
// 0x005EE790
void gfxRenderState::SetAmbient(unsigned int color)
{
	Ambient = color;
	Vector4 ambient((unsigned char)(color >> 16) * (1.0f / 255.0f), (unsigned char)(color >> 8) * (1.0f / 255.0f),
		(unsigned char)color * (1.0f / 255.0f), 1.0f);
	gfxSetRenderState(D3DRS_AMBIENT, color);
	lpD3DDevice->SetVertexShaderConstantF(gfxRegisterAmbient, &ambient.x, 1);
}
