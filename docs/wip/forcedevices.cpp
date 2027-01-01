// Not exact: retail tests &context for null (lea, test, je, and a return of DIENUM_STOP), the compiler drops that test here.
// Belongs in src/age/input/forcedevices.cpp.
#include "input/forcedevices.h"
#include "input/dinput8.h"

// The callbacks take the address of their context for the object, which works because no member is used.
// 0x00602470
BOOL CALLBACK ioForceDevices::EnumDeviceProc(const DIDEVICEINSTANCEA *instance, void *context)
{
	ioForceDevices *devices = (ioForceDevices *)&context;
	if (devices)
		return devices->EnumDevice(instance);
	return DIENUM_STOP;
}

// Round 7 (6 variants): The compiler drops the null test of &context in every form that was tried.
// 0x006024C0
BOOL CALLBACK ioForceDevices::EnumForceAxisProc(const DIDEVICEOBJECTINSTANCEA *object, void *context)
{
	ioForceDevices *devices = (ioForceDevices *)&context;
	if (devices)
		return devices->EnumForceAxis(object, (DWORD *)context);
	return DIENUM_STOP;
}
