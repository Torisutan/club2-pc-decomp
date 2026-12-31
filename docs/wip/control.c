// The rest of src/mcgame/control.c, which has the includes and the other functions.

// Not exact: retail scales the index once, [ecx*8+Bindings], ours shifts it first and then adds the address.
// 0x004676F0
const char *GetActionInputName(int set, int action)
{
	return GetInputName(Bindings[set][action].Source, Bindings[set][action].Parameter);
}

// Not exact: other registers, and retail reads Source again for each test.
// 0x00467EF0
void mcControl::ApplyBindings()
{
	Mapper->Clear();
	for (int i = 0; i < NUM_ACTIONS; i++) {
		Values[i].Reset();
		for (int j = 0; j < NumBindingSets; j++) {
			if (Bindings[j][i].Source || Bindings[j][i].Parameter) {
				if (Bindings[j][i].Source == ioMapper::KEY && (Bindings[j][i].Parameter == KEY_LCONTROL || Bindings[j][i].Parameter == KEY_RCONTROL))
					Mapper->Map(Bindings[j][i].Source, KEY_LCONTROL, KEY_RCONTROL, &Values[i]);
				else if (Bindings[j][i].Source == ioMapper::KEY && (Bindings[j][i].Parameter == KEY_LSHIFT || Bindings[j][i].Parameter == KEY_RSHIFT))
					Mapper->Map(Bindings[j][i].Source, KEY_LSHIFT, KEY_RSHIFT, &Values[i]);
				else
					Mapper->Map(Bindings[j][i].Source, Bindings[j][i].Parameter, &Values[i]);
			}
		}
	}
}

// Not exact: the early return is shared with the last one in ours, and retail keeps this in ebx.
// 0x00467FD0
bool mcControl::IsGasOnBrakeAxis()
{
	if (!ioJoystick::GetStick(SelectedStick).HasDevice() || !ioJoystick::GetStick(SelectedStick).IsWheel())
		return false;
	return Mapper->IsSameInput(&Values[ACTION_ANALOG_BRAKE], &Values[ACTION_ANALOG_GAS]);
}

// Not exact: only the order in which size is loaded and pushed for wcsncpy.
// 0x00468080
bool GetActionInputText(int set, int action, wchar_t *text, int size)
{
	USES_UNICODE;

	text[0] = 0;
	const char *name = GetActionInputName(set, action);
	if (!name)
		return false;
	if (*name) {
		if (strlen(name) == 1) {
			wcscpy(text, UNICODE_COPY(name));
		} else {
			wcsncpy(text, STRINGTABLE.Get(name)->Text, size);
			text[size - 1] = 0;
		}
	}
	return true;
}

// Not exact: retail has the address of InputDevices in every operand and 0 in ebx, and ends each case with its own copy of the last store.
// 0x00468140
void GetDeviceName(char *name, int size)
{
	int device = GetSelectedDevice();
	if (!InputDevices[device].Valid) {
		Errorf("Selected device is not valid!");
		strncpy(name, "invalid", size);
		name[size - 1] = 0;
		return;
	}
	switch (InputDevices[device].Type) {
	case mcInputDevice::JOYSTICK: {
		DIDEVICEINSTANCEW info;
		ioJoystick::GetStick(InputDevices[device].Index).GetDeviceInfo(&info);
		formatf(name, size, "inputdevice_%d", info.dwDevType);
		break;
	}
	case mcInputDevice::KEYBOARD:
		strncpy(name, "keyboard_only", size);
		break;
	case mcInputDevice::MOUSE:
		strncpy(name, "mouse", size);
		break;
	}
	name[size - 1] = 0;
}

// Not exact: retail has GetUserdataFolder inlined; as a static function of userdata.h it is called.
// 0x00468250
void SaveBindings()
{
	datParser parser("mapping");
	AddBindings(parser);

	char name[256];
	GetDeviceName(name, 255);
	Displayf("Saving: userdata/%s.map", name);

	char path[256];
	GetUserdataFolder(path, sizeof(path));
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	parser.Save(path, name, "map", false);
	CurrentFileMethods = methods;
}

// Not exact: the same as SaveBindings.
// 0x00468350
void LoadBindings()
{
	SetKeyboardBindings();
	switch (SelectedDevice) {
	case mcInputDevice::MOUSE:
		SetMouseBindings();
		break;
	case mcInputDevice::JOYSTICK:
		if (ioJoystick::GetStick(2).IsWheel())
			SetWheelBindings();
		else
			SetJoystickBindings();
		break;
	default:
		ClearBindings(BINDINGS_JOYSTICK);
		break;
	}

	datParser parser("mapping");
	AddBindings(parser);

	char name[256];
	GetDeviceName(name, 255);
	Displayf("Loading: userdata/%s.map", name);

	char path[256];
	GetUserdataFolder(path, sizeof(path));
	coreFileMethods *methods = CurrentFileMethods;
	CurrentFileMethods = &coreFileStandard;
	parser.Load(path, name, "map");
	CurrentFileMethods = methods;
}

// Not exact: ours loads DevicesFound into a register before the test and saves esi later.
// 0x00468490
mcControl::mcControl()
{
	Unknown00 = false;
	if (!DevicesFound) {
		DevicesFound = true;
		FindInputDevices();
		LoadBindings();
	}
#line 803
	Mapper = NEW ioMapper;
	Values = NEW ioValue[NUM_ACTIONS];
}
