// Functions of src/age/cam/viewcs.c that are not exact yet.

// The code is exact. match.py knows gfxRenderState::SetCamera only at 0x005EE900 (Matrix44); this is the overload at 0x005EE930 (Matrix34).
// 0x0057C390
void camViewCS::SetView()
{
	gfxRenderState::SetCamera(Current->Camera);
	if (UseGlobalClip)
		Viewport->Perspective(Current->GetFOV(), 0.0f, GetClipNear(), GetClipFar());
	else
		Viewport->Perspective(Current->GetFOV(), 0.0f, Current->GetNear(), Current->GetFar());
}
