// The constructor of sndManager. Its instructions, registers and order are those of the exe; only the padding differs: retail aligns
// the join after the stream path is chosen (0x005D3BB0), we align the loop that begins two bytes later, so the addresses after it move.
// The names are ours.
#include "snd_control/manager.h"
#include "snd_control/bank.h"
#include "snd_control/control.h"
#include "snd_control/control3d.h"
#include "snd_control/volumegroup.h"
#include "agesnd/miles.h"
#include "agesnd/sfx.h"
#include "agesnd/stream.h"
#include "agesnd/system.h"
#include "data/args.h"
#include "data/asset.h"
#include <string.h>

// Round 8 (4 variants): order of the arrays, the two branches turned round, for in place of while: the same 7 lines; one strcpy before the if: 41.
// 0x005D39D0
sndManager::sndManager(bool enabled, bool archive, int memory)
{
	Enabled = enabled;
	Archive = archive;
	Instance = this;
	if (Enabled)
		sndSystem::Init(64, 4, 4, memory);
	if (!sndSystem::IsStarted())
		Enabled = false;
	sndVolumeGroup::Init();

	bool useArchive = false;
	char path[256];
	if (datArgParser::Get("audiopath")) {
		const char *argument = 0;
		datArgParser::Get("audiopath", 0, &argument);
		strcpy(path, argument);
	}
	else
		strcpy(path, datAssetManager::GetPath());
	const char *archiveName = 0;
	if (datArgParser::Get("archive", 0, &archiveName)) {
		path[0] = 0;
		useArchive = true;
	}
	else if (Archive)
		useArchive = true;
	if (Enabled)
		sndSystem::Reset();

	char streamPath[256];
	if (useArchive && Enabled) {
		strcpy(streamPath, path);
		strcat(streamPath, "streams_pc.dat");
		sndStream::SetZipFile(streamPath);
		streamPath[0] = 0;
	}
	else {
		strcpy(streamPath, path);
		strcat(streamPath, "AUDIO\\STREAMS\\");
	}
	char songPath[256];
	strcpy(songPath, path);
	strcat(songPath, "AUDIO\\DirectMusic\\PC\\");
	char bankPath[256];
	strcpy(bankPath, path);
	strcat(bankPath, "AUDIO\\WBANKS\\");
	sndBankMgr::Create(bankPath);
	sndControl::InitClass(64, 4, 4, streamPath, songPath);
	sndControl::CreateDefaultGroup();
	snd3DControl::HardwarePositional = sndSystem::Caps.Positional != 0;
	snd3DControl::HardwareDoppler = sndSystem::Caps.Doppler != 0;

	static HPROENUM next = HPROENUM_FIRST;
	HPROVIDER provider;
	char *name;
	while (AIL_enumerate_3D_providers(&next, &provider, &name)) {
		Devices.Append(atString(name));
		DeviceIds.Append(provider);
	}
}
