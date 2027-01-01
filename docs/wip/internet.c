// Not exact yet. They belong in src/mcfe/internet.c, at their addresses.
#include "data/random.h"

// With a loop all instructions are equal, but ours collects the number in eax and the exe in ecx. StartNat has the same loop written out, since a
// loop is never expanded. 20 variants tried before the loop, 10 with it (types, shift as a loop variable or local, += and a reference).
// 0x00418120
inline int GetRandomNumber()
{
	int number = 0;
	for (int i = 0; i < 4; i++)
		number |= (LocalRandom.irand() & 0xff) << (i * 8);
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
// Round 9: 7 more variants without effect (ip in two steps, unsigned short port, int ip, Set in each branch); 26 lines differ. Limit reached.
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

// StartNat: the exe keeps the constant 2 (family and NAT_BUSY) in ebx, ours in esi (6 lines); all else is equal. The random number is a loop
// written out here, and the address is built with the default constructor and Set. 14 variants tried (types and order of the locals,
// order of the stores in the constructors).
// 0x00419590
void mcFeInternet::StartNat(int match)
{
	int cookie = 0;
	for (int i = 0; i < 4; i++)
		cookie |= (LocalRandom.irand() & 0xff) << (i * 8);
	NatCookie = cookie;
	SBServer server = Lobby->Servers[match].Server;
	unsigned int ip = SwapBytes(SBServerGetPublicInetAddress(server));
	int port = SBServerGetPublicQueryPort(server);
	netAddress address;
	address.Set(ip, port);
	Lobby->SendNatCookie(address, cookie);
	Lobby->BeginNat(cookie, 1, Lobby);
	NatState = NAT_BUSY;
}
