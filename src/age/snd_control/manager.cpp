#include "snd_control/manager.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "snd_control/volumegroup.h"
#include "agesnd/sfx.h"
#include "agesnd/system.h"

#include <string.h>

sndManager *sndManager::Instance;

// 0x005D3700
void sndManager::UpdateInstance()
{
	Instance->Update();
}

// 0x005D3710
void sndManager::Update()
{
	sndControl::UpdateAll();
	if (Enabled)
		sndSystem::Update();
}

// 0x005D3730
void sndManager::Pause()
{
	sndVolumeGroup::PauseAll(true);
}

// 0x005D3740
void sndManager::Resume()
{
	sndVolumeGroup::PauseAll(false);
}

// 0x005D3750
void sndManager::StopAll()
{
	sndControl::StopAll();
}

// 0x005D3760
void sndManager::SetOutputMode(int mode)
{
	if (Enabled)
		sndSystem::SetOutputMode(mode);
}

// 0x005D37F0
int sndManager::FindDevice(int type, const char *name)
{
	if (type == 0) {
		for (int i = 0; i < Devices.GetCount(); i++) {
			if (stricmp(Devices[i], name) == 0)
				return i;
		}
	}
	return -1;
}

// 0x005D3850
const char *sndManager::GetDeviceName(int type, int index)
{
	if (type == 0 && Devices.GetCount() > index)
		return Devices[index];
	return 0;
}

// 0x005D3890
bool sndManager::SetDevice(int type, int index)
{
	if (type == 0 && DeviceIds.GetCount() > index) {
		int id = DeviceIds[index];
		if (id) {
			sndSfx::SetProvider(0, id);
			return true;
		}
	}
	return false;
}

// 0x005D38D0
bool sndManager::SetDevice(int type, const char *name)
{
	if (type == 0) {
		int index = FindDevice(0, name);
		if (index >= 0)
			return SetDevice(0, index);
	}
	return false;
}

// 0x005D3900
sndManager::~sndManager()
{
	Devices.Resize(0);
	DeviceIds.Resize(0);
	sndControl::DeleteDefaultGroup();
	sndControl::QuitClass();
	sndBankMgr::Destroy();
	sndVolumeGroup::Quit();
	if (Enabled)
		sndSystem::Quit();
	if (Enabled)
		sndSystem::StopAll();
}
