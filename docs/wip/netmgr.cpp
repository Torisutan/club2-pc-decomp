// Not exact yet. They belong in src/mcgame/manager.cpp, at their addresses; its includes are needed.

// From docs/wip/internet.c.
inline int GetRandomNumber()
{
	int number = LocalRandom.irand() & 0xff;
	number |= (LocalRandom.irand() & 0xff) << 8;
	number |= (LocalRandom.irand() & 0xff) << 16;
	number |= LocalRandom.irand() << 24;
	return number;
}

// The exe builds the random number with other instructions for its last two bytes, as in GetRandomNumber of docs/wip/internet.c: it is the
// same inline. 9 variants tried.
// 0x00536160
void mcNetManager::UpdateConnections()
{
	if (!Unknown68)
		return;
	if (MyIndex == 0) {
		switch (PairState) {
		case PAIR_NONE:
		case PAIR_ALL_DONE:
			break;
		case PAIR_WAITING: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 30;
			break;
		}
		case PAIR_ONE_SUCCEEDED: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d partially succeeded", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 15;
			break;
		}
		case PAIR_ONE_FAILED: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode between peer %d and peer %d partially failed", PairPeers[0], PairPeers[1]);
			count = (count + 1) % 15;
			break;
		}
		default: {
			int i, j;
			for (i = 1; i < MaxPeers; i++) {
				if (IsValid(i)) {
					unsigned int missing = ValidMask & ~Peers[i].ConnectedMask;
					if (missing) {
						for (j = 1; j < MaxPeers; j++) {
							if ((missing & (1 << j)) && i != j) {
								Displayf("Must initiate NAT negotiation between peer %d and peer %d", i, j);
								PairCookie = GetRandomNumber();
								PairPeers[0] = i;
								PairPeers[1] = j;
								PairAddresses[0].Reset();
								PairAddresses[1].Reset();
								PairState = PAIR_WAITING;
								SendNatStart(i, j, PairCookie);
								return;
							}
						}
					}
				}
			}
			// Whoever cannot reach two of the others has to go.
			for (i = 1; i < MaxPeers; i++) {
				if (IsValid(i)) {
					int failed = 0;
					for (j = 1; j < MaxPeers; j++) {
						if (IsValid(j) && (ValidMask & Peers[j].Unknown5C & Peers[j].ConnectedMask & (1 << i)))
							failed++;
					}
					if (failed > 1)
						Eject(i, QUIT_NOT_RESPONDING);
				}
			}
			PairState = PAIR_ALL_DONE;
			break;
		}
		}
	} else {
		switch (NatState) {
		case NAT_NONE:
			break;
		case NAT_RUNNING: {
			static int count;
			if (count == 0)
				Displayf("NAT Negotiation mode with peer %d", NatPeer);
			count = (count + 1) % 30;
			break;
		}
		default:
			break;
		}
	}
}

// The exe computes the address of Players[i] before the test of StartingPhase, ours after it; the rest is the same. 7 variants tried.
// Round 8 (3 variants, 10 in all: limit): a reference to Players[i] before the test computes the address at the right place (14 lines instead of 24), but with the offset of Players in it (retail: this + i * 0x38 only), so it is not the source.
// 0x005377A0
void mcNetManager::UpdateHeartbeats()
{
	if (Heartbeats && MyIndex >= 0) {
		for (int i = 0; i < MaxPeers; i++) {
			if (i == MyIndex || !IsValid(i))
				continue;
			if (StartingPhase == 0 && (Phase == PHASE_READY || Phase == PHASE_STAGING)) {
				static int count;
				count = (count + 1) % 4;
				if (GetTimeSince(Clock, Players[i].HeartbeatSent, i) > HeartbeatInterval) {
					if (GetTimeSince(Players[i].HeartbeatSent, Players[i].HeartbeatReceived, i) > HeartbeatTimeout ||
						GetTimeSince(Clock, Players[i].HeartbeatReceived, i) > HeartbeatTimeout) {
						if (GetTimeSince(Clock, Players[i].HeartbeatReceived, i) < HeartbeatTimeout + HeartbeatGrace) {
							SendHeartbeat(i);
							Players[i].HeartbeatSent = Clock;
						} else if (MyIndex == 0) {
							Displayf("\n\nPeer %d not responding.  Disconnecting.\n\n", i);
							Eject(i, QUIT_NOT_RESPONDING);
						} else if (i == 0) {
							Displayf("\n\nHost not responding.  Disconnecting.\n\n");
							Quit(QUIT_NOT_RESPONDING);
						} else if (!(Players[i].Complaints & (1 << MyIndex))) {
							Displayf("\n\nPeer %d not responding.  Sending complaint to host.\n\n", i);
							SendComplaint(i);
							Players[i].AddComplaint(MyIndex);
						}
					}
				}
			}
		}
	}
}
