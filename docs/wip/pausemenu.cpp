// Parts of src/mcgame/pausemenu.cpp that are not exact yet. They were tested at their places in that file.

// ChangeDevice: the same instructions but one, other registers: retail keeps `this` in ebx, delta in edi and the 6 in ebp, ours in edi, ebp and
// ebx, and retail adds the two parts of Wrap in edx, ours in ecx. Tried: Wrap written out, with a local, with an if, as a while loop, as a for
// loop, the test with a break, Device in a second local, device declared first.
// A number that starts again after the last one. Our name.
static inline int Wrap(int value, int count)
{
	return value % count + (value < 0 ? count : 0);
}

// 0x0047D1E0
void mcPauseMenu::ChangeDevice(int delta)
{
	int item = OptionsPopup->Selected;
	CloseOptionsPopup();
	int device = Device;
	do
		device = Wrap(device + delta, MaxInputDevices);
	while (device != Device && !InputDevices[device].Valid);
	Device = device;
	OpenOptions(item);
}
