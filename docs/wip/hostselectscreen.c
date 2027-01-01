// Functions of src/mcfe/hostselectscreen.c that are not EXACT yet; they need its includes and definitions.

static int NatUpdateCount;               // 0x006957C4, for the message about it

// Whether the player has the city of the match and a car for it. Two places differ: retail keeps the end of the CARS_BIKES case (return true) and jumps
// back to it from CARS_COPS, we merge the third call of both. About 45 variants (? true : false, single ifs, inlines for the bikes and the cops, a
// default with break, return true behind the switch, break behind the returns). None is exact.
// 0x00435C30
static bool IsMatchUnlocked(int match)
{
	mcUnlocking &progress = PROGRESSMGR->Progress;
	if (progress.IsCityOpen(mcFeInternet::GetMatchCity(match), false)) {
		int car;
		switch (mcFeInternet::GetMatchCars(match)) {
			case mcFeInternet::CARS_LA:
				for (car = 0; car <= 9; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_PARIS:
				for (car = 10; car <= 18; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_TOKYO:
				for (car = 19; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_LA_PARIS:
				for (car = 0; car <= 18; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_PARIS_TOKYO:
				for (car = 10; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_LA_PARIS_TOKYO:
				for (car = 0; car <= 28; car++) {
					if (progress.IsCarUnlocked(car))
						return true;
				}
				break;
			case mcFeInternet::CARS_BIKES:
				return progress.IsCarUnlocked(6) || progress.IsCarUnlocked(15) || progress.IsCarUnlocked(24);
			case mcFeInternet::CARS_COPS:
				return progress.IsCarUnlocked(31) || progress.IsCarUnlocked(29) || progress.IsCarUnlocked(30);
			default:
				return true;
		}
	}
	return false;
}

// Exact in a test. It needs IsMatchUnlocked in the same file, which is static and gets match in eax. 1 variant.
// 0x004365E0
void mcFeHostSelectScreen::SelectMatch(int match)
{
	SelectedMatch = -1;
	int networkType = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::NetworkTypeVar, "uiVariable"))->GetInteger();
	if (match >= 0 && match < mcFeInternet::GetNumMatches()) {
		if (!NETMGR->GetNetworkAvailable()) {
			Errorf("Cannot select game because cable disconnected?");
			return;
		}
		if (networkType == mcFEHub::NETWORK_LAN) {
			JoinMatch(match, 0);
			return;
		}
		if (!mcFeInternet::HasMatchSettings(match)) {
			Errorf("Cannot select game because we don't yet know its filter settings");
			return;
		}
		SelectedMatch = match;
		if (SearchByName && !IsMatchUnlocked(match)) {
			State = StateLocked;
			NETMGR->Reset();
			Items->ErrorBox->SetText("HS_NotUnlockedMsgBox", "IO_OK", 1, 0, 0, 0, 0, 0, 0);
			Items->ErrorBox->Select(1);
			Items->ErrorBox->Show();
			Input->SetActive(false);
			return;
		}
		Items->Keyboard->SetText("");
		int car = static_cast<uiVariable *>((uiWidget *)uiBase::Get()->Find(mcFeNames::Player1Car, "uiVariable"))->GetInteger();
		if (mcFeInternet::IsCarAllowed(mcFeInternet::GetMatchCars(match), car)) {
			State = StateCheckPassword;
		} else {
			BadCarMatch = mcFeInternet::GetMatchID(match);
			State = StateShowBadCar;
		}
	} else
		Errorf("Selected race as it was disappearing - matchIndex=%d", match);
}
