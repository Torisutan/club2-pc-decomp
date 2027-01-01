// Not exact yet. They belong in src/mcfe/internet.c, at their addresses.

// The exe takes the third and the fourth byte with the same instructions as the first two (load the byte, then shift it to its place); ours puts
// the mask and the shift together. 12 variants tried (one expression, locals, a loop, an inline for one byte).
// Round 7: 8 more variants without effect.
// 0x00418120
inline int GetRandomNumber()
{
	int number = LocalRandom.irand() & 0xff;
	number |= (LocalRandom.irand() & 0xff) << 8;
	number |= (LocalRandom.irand() & 0xff) << 16;
	number |= LocalRandom.irand() << 24;
	return number;
}

// The exe has one more instruction: it copies the pointer to the one of the last character before the loop and again at its end, ours only
// once, at the start of the loop. 9 variants tried.
// Round 7: 5 more variants. One extra mov esi, eax is all that differs.
// 0x004184A0
int mcFeInternet::FindMatchesByName(const wchar_t *name)
{
	char ascii[64];
	char filter[256];
	int length = 0;
	while (*name) {
		const wchar_t *c = name++;
		ascii[length++] = (char)*c;
	}
	ascii[length] = 0;
	if (SameVersionOnly)
		formatf(filter, sizeof(filter), "hostname like '%%%s%%' and protover=%d", ascii, NETMGR->GetVersion());
	else
		formatf(filter, sizeof(filter), "hostname like '%%%s%%'", ascii);
	Lobby->StartListing(filter);
	SearchState = SEARCH_BUSY;
	return RESULT_OK;
}

// The exe swaps the bytes of the public address in another order (shifts the copy, masks the original) and has other registers in the last Set.
// 10 variants tried.
// 0x004192A0
int mcFeInternet::GetMatchAttributeAddress(int match, netAddress *address)
{
	SBServer server = Lobby->Servers[match].Server;
	unsigned int ip;
	int port;
	if (SBServerHasPrivateAddress(server)) {
		if (SwapBytes(SBServerGetPublicInetAddress(server)) == PublicIP) {
			// Both computers are behind the same router.
			ip = SwapBytes(SBServerGetPrivateInetAddress(server));
			port = SBServerGetPrivateQueryPort(server);
		} else if (SBServerDirectConnect(server)) {
			address->Set(SwapBytes(SBServerGetPublicInetAddress(server)), SBServerGetPublicQueryPort(server));
			return RESULT_OK;
		} else {
			Warningf("mcFeInternet::GetMatchAttributeAddress - Address is behind a NAT");
			return RESULT_BEHIND_NAT;
		}
	} else {
		ip = SwapBytes(SBServerGetPublicInetAddress(server));
		port = SBServerGetPublicQueryPort(server);
	}
	address->Set(ip, port);
	return RESULT_OK;
}

// The exe has GetRandomNumber inline here, although it calls it in Init; ours calls it. Not tried again since GetRandomNumber is not exact.
// 0x00419590
void mcFeInternet::StartNat(int match)
{
	int cookie = GetRandomNumber();
	NatCookie = cookie;
	SBServer server = Lobby->Servers[match].Server;
	unsigned int ip = SwapBytes(SBServerGetPublicInetAddress(server));
	int port = SBServerGetPublicQueryPort(server);
	netAddress address(ip, port);
	Lobby->SendNatCookie(address, cookie);
	Lobby->BeginNat(cookie, 1, Lobby);
	NatState = NAT_BUSY;
}
