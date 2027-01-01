// 10 variants: only the place of one mov (color is loaded before the fmul by 0.5)
// Another 6: no change.
// 3 more (the half as a named float): worse, 5 instructions fewer than retail.
// 0x00520F00
void mcSkyhat::GetClearColor(Vector3 &color) const
{
	if (Lightning) {
		Vector3 lightning;
		float flash = GetLightningColor(lightning);
		color.Add(ClearColor, Vector3(flash * 0.5f, flash * 0.5f, flash * 0.5f));
		if (color.x > 1.0f)
			color.x = 1.0f;
		if (color.y > 1.0f)
			color.y = 1.0f;
		if (color.z > 1.0f)
			color.z = 1.0f;
	} else {
		color = ClearColor;
	}
}
