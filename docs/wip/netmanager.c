// Not exact yet. They belong in src/mcgame/netmanager.c, at their addresses.

// Same instructions, but the code "Warningf; Displayf; return true" that both blocks share stands in the second block, in the exe in the
// first one, and the second jumps back to it. 10 variants tried (else-if chains, early returns, an inline for the two calls).
// Round 7: 2 more variants without effect.
// Round 9: 3 more: bytes in Displayf no effect, "%s" one instruction more, if (!GameSpyReady) first 33 lines. Limit reached.
// 0x00406C10
bool mcNetManagerDerived::HandleForeignPacket(int peer, const netAddress &from, const void *data, int size)
{
	const unsigned char *bytes = (const unsigned char *)data;
	if (size > 1 && bytes[0] == 0xFE && bytes[1] == 0xFD) {
		if (GameSpyReady) {
			if (p_mcLobby)
				p_mcLobby->ReceiveGameSpyPacket((const char *)data, size, from);
			else
				Warningf("Got GameSpy packet when mcLobby is uninitialized");
		} else {
			Warningf("Possible GameSpy packet received before GameSpy initialized");
			Displayf((const char *)data);
		}
		return true;
	}
	if (size > 5 && bytes[0] == 0xFD && bytes[1] == 0xFC && bytes[2] == 0x1E && bytes[3] == 0x66 && bytes[4] == 0x6A && bytes[5] == 0xB2) {
		if (GameSpyReady) {
			if (p_mcLobby)
				p_mcLobby->ReceiveNatPacket((const char *)data, size, from);
			else
				Warningf("Got NAT Negotiation packet when mcLobby is uninitialized");
		} else {
			Warningf("Possible NAT Negotiation packet received before GameSpy initialized");
			Displayf((const char *)data);
		}
		return true;
	}
	if (size > 0 && bytes[0] == '\\') {
		Warningf("Old-style gamespy packet of length %d ignored", size);
		return true;
	}
	return false;
}

// The first half and the end are the same. In the second loop the exe has i in ecx and the 0 of view in edx, which it also uses for the test of
// NumPlayers and for Layout = 0; ours has i in edx and view in ecx. 10 variants tried.
// 0x00408A00
void mcNetManagerDerived::HandleRaceConfig(mcRaceConfigPacket *packet, int peer)
{
	NextRace.City = packet->City;
	NextRace.TimeOfDay = packet->TimeOfDay;
	NextRace.Weather = packet->Weather;
	NextRace.RaceType = packet->RaceType;
	NextRace.Unknown038 = packet->Unknown038;
	NextRace.Unknown039 = NextRace.Unknown038 != 255;
	NextRace.NumPlayers = packet->NumPlayers;
	NextRace.Unknown161 = (packet->Flags & 0x01) != 0;
	NextRace.Unknown162 = (packet->Flags & 0x02) != 0;
	NextRace.Unknown163 = (packet->Flags & 0x04) != 0;
	NextRace.Unknown164 = (packet->Flags & 0x08) != 0;
	NextRace.UseCpvs = (packet->Flags & 0x10) != 0;
	NextRace.Unknown039 = (packet->Flags & 0x20) != 0;
	NextRace.Unknown02C = (packet->Flags & 0x40) != 0;
	NextRace.Teams = packet->TeamMode;
	NextRace.WeaponMode = packet->WeaponMode;
	NextRace.NumDrops = packet->NumDrops;
	NextRace.TimeLimit = packet->TimeLimit;
	NextRace.Unknown160 = packet->Unknown160;
	NextRace.SetRaceName(packet->RaceName);
	NextRace.AllowedCars = packet->Unknown030;

	int i;
	for (i = 0; i < mcRaceConfig::MaxPlayers; i++) {
		if (packet->Reason == CONFIG_CHANGED && i == MyIndex) {
			if (NextRace.Players[i].Car != packet->Cars[i])
				Warningf("Crisis averted.  Race config car does not match local player config.");
		} else {
			NextRace.Players[i].SetCar(packet->Cars[i]);
			NextRace.Players[i].Paint = packet->Paints[i];
			NextRace.Players[i].Team = packet->GetTeam(i);
		}
	}
	for (i = 0; i < NextRace.NumPlayers; i++) {
		int view = 0;
		NextRace.Players[i].Controller = i;
		if (i != NETMGR->GetMyIndex())
			view = -1;
		NextRace.Players[i].View = view;
		NextRace.Players[i].Unknown20 = view;
		NextRace.Players[i].Unknown18 = view;
	}
	if (packet->RaceType == mcRaceConfig::TYPE_DETONATE || packet->RaceType == mcRaceConfig::TYPE_CTF)
		NextRace.PedestrianDensity = (packet->Flags & 0x08) ? 3 : 0;
	NextRace.Layout = 0;
	NextRace.NumViews = 1;
	NextRace.Unknown159 = true;
	NextRace.Unknown15C = NETMGR->GetMyIndex();

	int mode = MODE_1;
	if (!NextRace.Unknown039) {
		int index = -1;
		mcConfig::LookupRace(NextRace.City, NextRace.RaceName, index);
		mode = CityData[NextRace.City].RaceInfo[index].Type != 0;
	}
	GameMode = mode;
	if (GAMESTATE->State == mcGameStateBase::STATE_FRONTEND && HUB)
		HUB->GetWaitForPlayers()->ReceivedNewRaceConfig();
}
