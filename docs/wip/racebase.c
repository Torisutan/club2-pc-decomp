// Parts of src/mcgame/racebase.c that are not exact yet. They were tested at their places in that file.
#include "mchud/hudLapCounter.h"

// LoadBangers: the same instructions but one: matrix.d.Add(position) loads position.x first, retail loads matrix.d.x; y and z agree.
// With Add(position, matrix.d) only the place of that fadd differs. Also tried: a reference to matrix.d, the sum with Set, operator+.
// Round 7: 10 more variants without effect.
// 0x004836B0
bool mcRaceBase::LoadBangers(datBaseTokenizer &tokenizer)
{
	NumBangers = tokenizer.GetInt();
	bool create = !CurrentRace.Unknown159;
	if (create)
		mcBangerManager::Get()->SetNumRaceBangers(NumBangers);
	for (int i = 0; i < NumBangers; i++) {
		char type[64];
		tokenizer.GetToken(type, sizeof(type) - 1);
		Vector3 position, direction;
		tokenizer.GetVector(position);
		tokenizer.GetVector(direction);
		Matrix34 matrix;
		matrix.Identity();
		matrix.RotateY(-atan2f(direction.z, direction.x));
		matrix.d.Add(position);
		tokenizer.GetFloat();
		tokenizer.GetFloat();
		mcRaceBanger *banger = 0;
		if (create)
			banger = mcBangerManager::Get()->AddRaceBanger(i, matrix, type);
		for (int j = 0; j < 4; j++) {
			char animation[64];
			tokenizer.GetToken(animation, sizeof(animation) - 1);
			if (create && animation[0])
				banger->LoadAnimation(j, animation);
		}
		if (create) {
			banger->Reset();
			banger->InitLights();
		}
	}
	return true;
}

// LoadAutoCopNodes: one operand: the store to Radius2 is [ebx+edx+0Ch], retail has [edx+ebx+0Ch].
// The same with a pointer to the node for SetRadius only; with one for both calls, or without the local radius, more differs.
// Round 7: 5 more variants without effect.
// Round 9: 3 more: an inline for position and radius 27 lines, one for the position no effect, without the local radius 24. Limit reached.
// 0x00484130
bool mcRaceBase::LoadAutoCopNodes(datBaseTokenizer &tokenizer)
{
	int count = tokenizer.GetInt();
	NumAutoCopNodes = count;
	if (count) {
#line 2344
		AutoCopNodes = NEW mcAutoCopNode[count];
		for (int i = 0; i < NumAutoCopNodes; i++) {
			char name[128];
			tokenizer.GetToken(name, sizeof(name) - 1);
			Vector3 position;
			tokenizer.GetVector(position);
			float radius = tokenizer.GetFloat();
			AutoCopNodes[i].Position.Set(position);
			AutoCopNodes[i].SetRadius(radius);
		}
		for (i = 0; i < NumAutoCopNodes; i++)
			aiCopMgr::AddRespawnImmuneArea(&AutoCopNodes[i]);
	}
	return true;
}

// PlacePlayers: same structure (grid, all cases of the switch). Constructors with the calls of cosf and sinf as arguments give
// the start of retail. Frame 0x48, retail 0x44: retail keeps the number of players in ebp, here it is on the stack, and the
// number of CurrentRace has a register. First real difference: the order of the pushes and that register.
// 15 variants: Set, members one by one, the cosine and sine taken from the first vector, a copy of the place, sums of the offset
// as a + b, the locals declared at the top. Retail loads a byte at 0x006C3421 in the case of one player and does not use it.
// 0x00484750
void mcRaceBase::PlacePlayers(const Vector4 *position)
{
	float heading = position->w;
	Vector3 right(cosf(heading), 0.0f, -sinf(heading));
	Vector3 back(sinf(heading), 0.0f, cosf(heading));
	int count = 0;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (PLAYERMGR->IsValid(i))
			count++;
	}
	signed char places[8];
	memset(places, -1, sizeof(places));
	int seed = CurrentRace.City * 2003 + CurrentRace.TimeOfDay * 127 + CurrentRace.Weather * 101 + 6211;
	for (i = 0; i < count; i++) {
		int player;
		do {
			seed = seed * 214013 + 2531011;
			player = (seed >> 16 & 0x7fff) % CurrentRace.NumPlayers;
		} while (!PLAYERMGR->IsValid(player) || places[player] != -1);
		places[player] = i;
		Vector4 start(*position);
		Vector3 offset(0.0f, 0.0f, 0.0f);
		if (CurrentRace.Unknown039) {
			switch (count) {
			case 1:
				offset.Zero();
				break;
			case 2:
				offset.Scale(right, (i - 0.5f) * 3.0f);
				break;
			case 3:
			case 4:
				offset.Scale(right, ((i & 1) - 0.5f) * 3.0f);
				offset.AddScaled(back, ((i >> 1) - 0.5f) * 6.0f);
				break;
			case 5:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 0.5f) * 6.0f);
				if (i >= 3)
					offset.AddScaled(right, 1.5f);
				break;
			case 6:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 0.5f) * 6.0f);
				break;
			case 7:
				offset.Zero();
				if (i == 0 || i == 3)
					offset.Scale(right, -1.5f);
				else if (i == 2 || i == 5)
					offset.Scale(right, 1.5f);
				if (i == 0 || i == 2)
					offset.AddScaled(back, -3.0f);
				else if (i == 3 || i == 5)
					offset.AddScaled(back, 3.0f);
				else if (i == 1)
					offset.AddScaled(back, -6.0f);
				else if (i == 6)
					offset.AddScaled(back, 6.0f);
				break;
			case 8:
				offset.Scale(right, (i % 3 - 1.0f) * 3.0f);
				offset.AddScaled(back, (i / 3 - 1.0f) * 6.0f);
				if (i >= 6)
					offset.AddScaled(right, 0.5f);
				break;
			}
		} else {
			switch (count) {
			case 1:
				offset.Zero();
				break;
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
				offset.Scale(right, ((i & 1) - 0.5f) * 3.0f);
				offset.AddScaled(back, (i >> 1) * 6.0f);
				break;
			}
		}
		start.x += offset.x;
		start.y += offset.y;
		start.z += offset.z;
		GetPlayer(player)->SetStartPosition(start);
	}
}

// FUN_00485560: the loop over the players counts from TimeLeft (+8), retail from Finished (+4). One alignment jump.
// Players[i] without the pointer, a local for Finished and a nested if do not change that.
// Round 9: 5 more variants (TimeLeft without the local time, a reference, Players + i, the pointer before IsValid): the same, or 28 lines.
// 0x00485560
void mcRaceBase::FUN_00485560()
{
	if (!Timed || RACESTATE->State != mcRaceState::STATE_RACING && RACESTATE->State != mcRaceState::STATE_FIRST_FINISHED)
		return;
	for (int i = 0; i < CurrentRace.NumPlayers; i++) {
		if (!PLAYERMGR->IsValid(i))
			continue;
		mcPlayerProgress *progress = &Players[i];
		float time = progress->TimeLeft;
		int before = (int)(time * 0.2f);
		time -= RACESTATE->GetSeconds();
		progress->TimeLeft = time;
		if (before != (int)(time * 0.2f))
			AUDIOMGR->CountDown(i, before * 5);
		if (progress->TimeLeft <= 0.0f && !progress->Finished) {
			progress->OutOfTime = true;
			progress->Won = false;
			progress->TimeLeft = 0.0f;
			PlayerFinished(i);
			progress->Finished = true;
		} else if (progress->Finished)
			progress->TimeLeft = 0.0f;
	}
	for (i = 0; i < OPPONENTMGR->GetNumOpponents(); i++) {
		Opponents[i].TimeLeft -= RACESTATE->GetSeconds();
		if (Opponents[i].TimeLeft <= 0.0f)
			Opponents[i].TimeLeft = 0.0f;
	}
}

// UpdatePlaces: the compiler unrolls the loop for DistanceToPlayer here and keeps the minimum on the x87 stack, in retail it is in
// memory and the loop is not unrolled. The other registers follow from that. if/else for ?:, Min and a pointer to the player do not help.
// 0x004864B0
void mcRaceBase::UpdatePlaces()
{
	for (int i = 0; i < RACERS->Count; i++)
		Racers[i]->Place = 1;
	Teams[0].Place = 1;
	Teams[1].Place = 1;
	Teams[2].Place = 1;
	bool drops = IsDropRace(Type);
	for (i = 0; i < RACERS->Count; i++) {
		mcRaceProgress *a = Racers[i];
		if (a->IsPlayer() && !PLAYERMGR->IsValid(i)) {
			a->Place++;
			continue;
		}
		if (drops) {
			int count = a->Drops;
			for (int j = i + 1; j < RACERS->Count; j++) {
				mcRaceProgress *b = Racers[j];
				int other = b->Drops;
				if (b->IsPlayer() && !PLAYERMGR->IsValid(j))
					b->Place++;
				else if (count < other)
					a->Place++;
				else if (count > other)
					b->Place++;
			}
		} else {
			for (int j = i + 1; j < RACERS->Count; j++) {
				mcRaceProgress *b = Racers[j];
				if (b->IsPlayer() && !PLAYERMGR->IsValid(j))
					b->Place++;
				else if (a->Arrested)
					a->Place++;
				else if (b->Arrested)
					b->Place++;
				else if (a->OutOfTime) {
					if (b->OutOfTime) {
						if (a->Time > b->Time)
							a->Place++;
						else
							b->Place++;
					} else
						a->Place++;
				} else if (b->OutOfTime)
					b->Place++;
				else if (a->Finished && b->Finished) {
					if (a->Time > b->Time)
						a->Place++;
					else
						b->Place++;
				} else if (a->Finished)
					b->Place++;
				else if (b->Finished)
					a->Place++;
				else if (a->Distance > b->Distance)
					a->Place++;
				else
					b->Place++;
			}
		}
		if (!a->IsPlayer()) {
			float distance = FLT_MAX;
			for (int j = 0; j < CurrentRace.NumPlayers; j++) {
				float d = Players[j].Finished ? 0.0f : Players[j].Distance - a->Distance;
				if (d < distance)
					distance = d;
			}
			OPPONENTMGR->GetOpponent(i - CurrentRace.NumPlayers)->Brain->DistanceToPlayer = distance;
		}
	}
	if (CurrentRace.Teams) {
		for (i = 1; i < 3; i++) {
			int count = Teams[i].Drops;
			for (int j = i + 1; j < 3; j++) {
				if (count < Teams[j].Drops)
					Teams[i].Place++;
				else if (count > Teams[j].Drops)
					Teams[j].Place++;
			}
		}
	}
}

// FUN_00489710: the race of the race editor. 77 lines of 487 differ (206 before), 23 without registers; the frame and the stack places are right. What
// helped: each branch stores ResetPositions[0] and the heading itself (the exe merges the heading behind the if), and the numbers of the two roads are
// named before GetRoad. First difference: for a point on an intersection the exe copies center.y as a float and keeps it for both stores, this copies it
// as an integer. Naming point->Intersection too puts the registers there right (33 lines), but then the two NEW share their tail, which the exe does not
// do. The rest is ebp for a pointer that the exe has on the stack, and in the last loop [edi+edx] for [edx+edi]. It needs GetGridOffset to be there
// without static: with a call the compiler gives a static function its own calling convention. About 25 variants.
// 0x00489710
bool mcRaceBase::FUN_00489710()
{
	mcRaceEditor *editor = mcRaceEditor::Create();
	editor->FUN_004140c0();
	if (FUN_0040beb0() > 1)
		Type = EditorRace.RaceType;
	else
		Type = 0;
	RACESTATE->BeforeCountdownLength = 0.5f;
	RACESTATE->CountdownLength = 3.0f;
	RaceStartTime = 0.0f;
	NumLaps = editor->NumLaps;
	SetDefaultAudio();
	FollowMaxDistance = 200.0f;
	FollowCountdown = 5.0f;
	SetupRoads();
	ResetRoads();
	NumShortcuts = 0;
	MaxShortcuts = 0;
	NumOpponents = editor->NumOpponents;
	if (CurrentRace.Unknown159)
		NumOpponents = 0;
	if (NumOpponents > 0)
		FUN_00489670();

	// The first two checkpoints give the direction.
	Vector3 direction;
	direction.Zero();
	if (FUN_0040beb0() > 1) {
		int count = 0;
		if (NumOpponents > 0) {
			aiPathGraph *route = editor->FUN_00412b70(count);
			route->Race = this;
			int from = route->Points[0].Road;
			aiRoad *road = RAILNETWORK->GetRoad(from);
			Vector3 first(road->Center.x, 0.0f, road->Center.y);
			int to = route->Points[1].Road;
			road = RAILNETWORK->GetRoad(to);
			direction.Set(road->Center.x, 0.0f, road->Center.y);
			direction.Subtract(first);
			direction.Normalize();
			delete route;
		} else {
			Vector3 first = editor->Points[editor->FUN_0040dfe0(0)].Position;
			const Vector3 &second = editor->Points[editor->FUN_0040dfe0(1)].Position;
			direction.Set(second.x, 0.0f, second.z);
			direction.Subtract(first);
			direction.Normalize();
		}
	}

	int index = FUN_0040beb0() ? editor->FUN_0040dfe0(0) : 0;
	mcRacePoint *point = &editor->Points[index];
	Vector3 position;
	float heading;
	if (!point->Placed) {
		aiRoad *road = RAILNETWORK->GetRoad(point->Intersection);
		Vector2 center = road->Center;
		position.y = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[0])->StartNode)->Position.y;
		position.x = center.x;
		position.z = center.y;
		Vector4 &start = ResetPositions[0];
		start.x = position.x;
		start.y = position.y;
		start.z = position.z;
		heading = atan2f(-direction.x, -direction.z);
		start.w = heading;
	} else {
		position.Set(point->Position);
		if (EditorCity == mcRaceConfig::CITY_TOKYO && (index == 117 || index == 118 || index == 119 || index == 120 || index == 121))
			position.y += 8.0f;
		Vector4 &start = ResetPositions[0];
		start.x = position.x;
		start.y = position.y;
		start.z = position.z;
		heading = atan2f(-direction.x, -direction.z);
		start.w = heading;
	}

	if (FUN_0040beb0() > 1) {
		NumCheckpoints = FUN_0040beb0() - 1;
		if (NumLaps > 1)
#line 854
			Checkpoints = NEW mcCheckpoint[NumCheckpoints + 1];
		else
			Checkpoints = NEW mcCheckpoint[NumCheckpoints];
		editor->FUN_0040e3d0(&Checkpoints[0], 0);
		RaceStartTime = Checkpoints[0].Time;
		if (RaceStartTime < 5.0f) {
			Checkpoints[0].Time = 5.0f;
			RaceStartTime = 5.0f;
		}
		int i;
		for (i = 0; i < NumCheckpoints; i++)
			editor->FUN_0040e3d0(&Checkpoints[i], i + 1);
		if (NumLaps > 1) {
			NumCheckpoints++;
			editor->FUN_0040e3d0(&Checkpoints[i], 0);
		}
		LinkCheckpoints();

		Unknown010 = NumOpponents;
		if (NumOpponents > 0) {
#line 884
			OpponentInfo = NEW mcRaceOpponent[NumOpponents];
			Opponents = NEW mcOpponentProgress[NumOpponents];
			for (i = 0; i < NumOpponents; i++) {
				OpponentInfo[i].Car = editor->OpponentCars[i];
				Vector3 start(0.0f, 0.0f, 0.0f);
				GetGridOffset(position, direction, i, NumOpponents, start);
				start.Add(position);
				OpponentInfo[i].StartPosition.Set(start, heading);
				OpponentInfo[i].Enabled = true;
				OpponentInfo[i].RespawnCop = false;
				OpponentInfo[i].CopBehaveRam = false;
				OpponentInfo[i].CopBehaveNudge = false;
				OpponentInfo[i].CopBehaveBlock = false;
				OpponentInfo[i].CopBehaveAlongside = false;
				OpponentInfo[i].AttackPlayersOnly = false;
				OpponentInfo[i].InitialSpeed = 0.0f;
				OpponentInfo[i].Kind = mcRaceOpponent::KIND_CAR;
				mcUnlocking &progress = PROGRESSMGR->Progress;
				if (progress.IsSlipstreamUnlocked(true))
					OpponentInfo[i].Personality[mcRaceOpponent::USE_SST] = -5;
				OpponentInfo[i].Personality[mcRaceOpponent::PERSONALITY_5] = -4;
				if (progress.IsBurnoutUnlocked(true))
					OpponentInfo[i].Personality[mcRaceOpponent::USE_BURNOUT_START] = -4;
				int count = 0;
				OpponentInfo[i].Route = editor->FUN_00412b70(count);
				OpponentInfo[i].Route->Race = this;
				OpponentInfo[i].Route->RedoStartCutOnLap = false;
				OpponentInfo[i].Route->NumLaps = NumLaps;
			}
		}
	} else {
		NumOpponents = 0;
		Unknown010 = 0;
	}
	mcRaceEditor::Destroy();
	return true;
}

// The results, 4,224 bytes with the table of the switch, the same size as retail. It needs mchud/hudLapCounter.h. 243 lines of 1,249 differ (810
// before); the frame is right now. What helped: ->Text in place of ->GetText() for the best lap (it frees one place on the stack), and the three parts
// of the time declared at the top. The rest is registers and places on the stack. First difference: the place of multiplier, 0x60 for 0x5C. The cause is
// in the loop over Order: retail keeps row - 1 in ebx through the whole body, and the size of the first wide copy and the pointer to ResultText[i] on
// the stack; this does the opposite. Without effect: the places of USES_UNICODE and of the declarations, a name for row - 1 or Order[i], a named pointer
// to the text. Disable(row) before row++ is much worse. About 25 variants.
// 0x00487370
void mcRaceBase::UnknownA4(bool accept)
{
	int row = 0;
	int i;
	int minutes, seconds, hundredths;
	char text[64];
	PAUSEMENU->CloseAllBut(PAUSEMENU->Popup);
	Popup = PAUSEMENU->Popup;
	Popup->Clear();
	Popup->Flags = mcPopup::FLAG_DISABLED_COLOR_SAME;
	Popup->Unknown488 = false;
	Popup->SetNumColumns(2);
	Popup->TeamColors[0] = &Teams[1].Color;
	Popup->TeamColors[1] = &Teams[2].Color;
	if (!IsDropRace(Type))
		UpdateOrder();

	if (NETMGR->IsActive() && NETMGR->GetUnknown68() && !NETMGR->PointsDone) {
		for (int place = 0; place < 4; place++) {
			if (NETMGR->GetMyIndex() == Order[place]) {
				int multiplier;
				switch (place) {
				case 0:
					multiplier = 10;
					break;
				case 1:
					multiplier = 5;
					break;
				case 2:
					multiplier = 2;
					break;
				case 3:
					multiplier = 1;
					break;
				default:
					multiplier = 0;
					break;
				}
				int beat = 0;
				for (int j = 0; j < mcRaceConfig::MaxPlayers; j++) {
					if (j != NETMGR->GetPeerCount() && Players[j].Name[0])
						beat++;
				}
				beat -= place;
				Displayf("Placed: %d, Beat: %d, Multiplier: %d", place, beat, multiplier);
				int race = -1;
				bool drops = CurrentRace.IsDropRace();
				if (!CurrentRace.Unknown039 && !drops) {
					race = -1;
					mcConfig::LookupRace(CurrentRace.City, CurrentRace.RaceName, race);
					int hookman = -1;
					if (mcConfig::FindHookman(CurrentRace.City, race, hookman))
						NETMGR->AddHookmanPoints(beat * multiplier);
					else
						NETMGR->AddRacePoints(beat * multiplier);
				} else {
					Displayf("No points awarded in this game mode! (race:%d)", race);
					NETMGR->PointsDone = true;
				}
				break;
			}
		}
	}

	int winners = 0;
	for (i = 0; i < CurrentRace.NumPlayers; i++) {
		if (Players[i].Won)
			winners++;
	}
	bool won = false;
	for (i = 0; i < CurrentRace.NumPlayers; i++) {
		if (Players[i].Won) {
			won = true;
		if (CurrentRace.NumViews == 1 && CurrentRace.Players[i].View == 0) {
				if (winners == 1)
					Popup->SetHeading("hud_you_win");
				else
					Popup->SetHeading("hud_tie");
			} else if (winners != 1)
				Popup->SetHeading("hud_tie");
			else if (CurrentRace.Unknown159) {
				USES_UNICODE;
		static wchar_t heading[64];
				swprintf(heading, UNICODE_COPY("%s Won"), Players[i].Name);
				Popup->Heading = heading;
			} else {
				char heading[32];
				formatf(heading, sizeof(heading), "Player %d Won", i + 1);
				Popup->SetHeading(heading);
			}
			break;
		}
	}
	if (!won)
		Popup->SetHeading("hud_you_lost");

	if (!IsDropRace(Type)) {
		for (i = 0; i < NumOrder; i++) {
			Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
			ShowName(Order[i], row);
			bool player = Order[i] < CurrentRace.NumPlayers;
			Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
			if (Racers[Order[i]]->Arrested) {
				formatf(text, sizeof(text), "arrested");
				Popup->SetItem(text, row, 1, NullCallback, 0, NullCallback);
			} else if (Racers[Order[i]]->Finished) {
				float time = Racers[Order[i]]->Time;
				if (time > 1.0f) {
					USES_UNICODE;
					minutes = (int)(time / 60.0f);
					seconds = (int)time % 60;
					hundredths = (int)(time * 100.0f) % 100;
					if (minutes > 99) {
						minutes = 99;
						seconds = 59;
						hundredths = 99;
					}
					formatf(ResultText[i], sizeof(ResultText[i]), "%i:%02i:%02i", minutes, seconds, hundredths);
					Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
				} else {
					Popup->SetItem(STRINGTABLE.Get("hud_time_up")->GetText(), row, 1, NullCallback, NullCallback, true, 0);
				}
			} else {
				formatf(text, sizeof(text), "incomplete");
				Popup->SetItem(text, row, 1, NullCallback, 0, NullCallback);
			}
			row++;
			Popup->Disable(row - 1);
			if (player && PLAYERMGR->IsValid(Order[i])) {
				hudHud *hud = PLAYERMGR->GetPlayer(Order[i])->GetHud();
				if (hud && hud->GetLapCounter()->GetNumLaps() > 1) {
					USES_UNICODE;
					if (NETMGR->IsActive()) {
						if (NETMGR->IsValid(Order[i])) {
							Vector4 color;
							color.Set(ICONGLOBAL->m_iconColor[0]);
							color.Scale(200.0f);
							color.x += 10.0f;
							color.y += 10.0f;
							color.z += 10.0f;
							Popup->ItemTeams[row] = PackColor255(color);
						}
					} else {
						Vector4 color;
						color.Set(ICONGLOBAL->m_iconColor[Order[i]]);
						color.Scale(200.0f);
						color.x += 10.0f;
						color.y += 10.0f;
						color.z += 10.0f;
						Popup->ItemTeams[row] = PackColor255(color);
					}
					formatf(ResultText[i], sizeof(ResultText[i]), "Best Lap:");
					const wchar_t *bestLap = STRINGTABLE.Get(ResultText[i])->Text;
					Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
					Popup->SetItem(bestLap, row, 0, NullCallback, NullCallback, true, 0);
					Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
					float time = hud->GetLapCounter()->GetBestTime();
					if (time == 10000.0f)
						formatf(ResultText[i], sizeof(ResultText[i]), "N/A");
					else {
						minutes = (int)(time / 60.0f);
						seconds = (int)time % 60;
						hundredths = (int)(time * 100.0f) % 100;
						if (minutes > 99) {
							minutes = 99;
							seconds = 59;
							hundredths = 99;
						}
						formatf(ResultText[i], sizeof(ResultText[i]), "%i:%02i:%02i", minutes, seconds, hundredths);
					}
					Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
					row++;
					Popup->Disable(row - 1);
				}
			}
		}
	} else if (CurrentRace.Teams) {
		if (Teams[2].Drops < Teams[1].Drops)
			Popup->SetHeading("red_team_win");
		else if (Teams[2].Drops > Teams[1].Drops)
			Popup->SetHeading("blue_team_win");
		else
			Popup->SetHeading("team_game_tie");
		ShowTeam(0, 1);
		Popup->Disable(0);
		row = 1;
		for (int i = 0; i < RACERS->Count; i++) {
			if (RACERS->Racers[i] && RACERS->Racers[i]->Team == 1 && (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(i))) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(i, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[i], sizeof(ResultText[i]), "%5d", Racers[i]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
		ShowTeam(row, 2);
		Popup->Disable(row);
		row++;
		for (int i = 0; i < RACERS->Count; i++) {
			if (RACERS->Racers[i] && RACERS->Racers[i]->Team == 2 && (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(i))) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(i, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[i], sizeof(ResultText[i]), "%5d", Racers[i]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
	} else {
		for (int i = 0; i < RACERS->Count; i++) {
			if (!CurrentRace.Unknown159 || PLAYERMGR->IsValid(i)) {
				Popup->SetAlign(row, 0, mcPopup::ALIGN_LEFT);
				ShowName(i, row);
				Popup->SetAlign(row, 1, mcPopup::ALIGN_RIGHT);
				USES_UNICODE;
				formatf(ResultText[i], sizeof(ResultText[i]), "%5d", Racers[i]->Drops);
				Popup->SetItem(UNICODE_COPY(ResultText[i]), row, 1, NullCallback, NullCallback, true, 0);
				row++;
				Popup->Disable(row - 1);
			}
		}
	}

	if (accept) {
		Popup->SetColumnSpan(row, 0, 2);
		Popup->SetItem("Accept", row, 0, datCallback((void (datBase::*)())&mcRaceBase::FUN_00485540, this), 0, NullCallback);
		Popup->InputDisabled = false;
		if (CurrentRace.Unknown159)
			Popup->Player = CurrentRace.Unknown15C;
		else
			Popup->Player = 0;
	} else
		Popup->InputDisabled = true;
	POPUPMGR->Open(Popup, true);
	mcPopup::UseModelTexture = true;
}
