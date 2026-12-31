// Rest of src/mcaudio/citywalla.c. It also needs data/timemgr.h, mcai/railnetwork.h, mcgame/mcdata.h and mcgame/playermgr.h.
// Update: the original calls 0x00469FD0 (mcRacer::GetMatrix) directly, not through the vtable, after it has read RAILNETWORK; probably
// an inline that is missing here. The registers after it differ as a result.
// The crowd gets quieter between 40 and 140 miles per hour.
#define LOUD_SPEED 17.8816f
#define QUIET_SPEED 62.5856f
#define QUIET_VOLUME 0.25f

// 0x00534510
void mcCityWalla::Update()
{
	if (!Control)
		return;

	float volume = 1.0f;
	mcPlayer *player = PLAYERMGR->GetPlayer(CurrentRace.GetPlayer());
	float speed = player->GetVelocity().Mag();
	if (speed > LOUD_SPEED) {
		if (speed < QUIET_SPEED)
			volume = 1.0f - (speed - LOUD_SPEED) * ((1.0f - QUIET_VOLUME) / (QUIET_SPEED - LOUD_SPEED));
		else
			volume = QUIET_VOLUME;
	}

	int rail = RAILNETWORK->FindRail(player->GetMatrix().d);
	if (rail >= 0) {
		int hood = RAILNETWORK->GetRoad(RAILNETWORK->GetRail(rail)->Road)->Unknown04;
		if (hood != Hood) {
			// Not at once, for roads that run along the border.
			if (!(Unknown10 > 2.0f) && Hood >= 0)
				Unknown10 += datTimeManager::GetSeconds();
			else {
				Unknown10 = 0.0f;
				Hood = hood;
				Control->Stop();
				if (Playlists[hood])
					Playlists[hood]->PlayRandom(Control, false);
			}
		} else {
			Unknown10 = 0.0f;
			if (Playlists[Hood] && !Control->IsPlaying())
				Playlists[Hood]->PlayRandom(Control, false);
		}
	}
	if (Control)
		Control->SetVolume(volume);
}

