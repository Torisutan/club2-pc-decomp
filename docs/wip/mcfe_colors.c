// Functions of src/mcfe/colors.c that are not EXACT yet; they need its includes and definitions.

// GetColor: 12 lines, all in the sum: retail loads result.y and .z and adds those of white, ours the other way round. 10 variants.
// Round 7: about 16 more variants without effect.
// 0x004356E0
Vector4 mcFeColors::GetColor(int color, bool ignoreMessageMode)
{
	if (ignoreMessageMode)
		return CurrentColors[color];
	Vector4 result;
	if (color >= CentralMenuRestOfText && color <= CentralMenuMessageModeMultiplier)
		result = CurrentColors[CentralMenuMessageModeMultiplier];
	else if (color >= IconMenuRegular && color <= IconMenuMessageModeMultiplier)
		result = CurrentColors[IconMenuMessageModeMultiplier];
	else if (color >= ListMenuRegular && color <= ListMenuMessageModeMultiplier)
		result = CurrentColors[ListMenuMessageModeMultiplier];
	else if (color >= BigIconsRegular && color <= BigIconsMessageModeMultiplier)
		result = CurrentColors[BigIconsMessageModeMultiplier];
	else if (color >= HeadingTextRegular && color <= HeadingMessageModeMultiplier)
		result = CurrentColors[HeadingMessageModeMultiplier];
	else if (color >= KeyboardKey && color <= KeyboardMessageModeMultiplier)
		result = CurrentColors[KeyboardMessageModeMultiplier];
	else if (color == GenericMessageModeMultiplier)
		result = CurrentColors[GenericMessageModeMultiplier];
	else
		result.Set(1.0f);
	result.Scale(MessageMode);
	Vector4 white(1.0f, 1.0f, 1.0f, 1.0f);
	white.Scale(1.0f - MessageMode);
	result.Add(white);
	if (color != GenericMessageModeMultiplier && color != CentralMenuMessageModeMultiplier && color != IconMenuMessageModeMultiplier &&
		color != ListMenuMessageModeMultiplier && color != BigIconsMessageModeMultiplier && color != HeadingMessageModeMultiplier &&
		color != KeyboardMessageModeMultiplier)
		result.Multiply(CurrentColors[color]);
	return result;
}
