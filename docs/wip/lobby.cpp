// The function of src/mcgame/lobby.cpp that does not match yet.
#include "mcgame/lobby.h"

#include <winsock.h>
#include "core/output.h"
#include "gamespy/natneg.h"
#include "mcgame/netmgr.h"

// The same instructions, but the two swaps of the IP use other registers for the temporaries (EDI, which held the 2 of Family, and not EBX), and
// Family is stored earlier. 10 variants.
// 0x00538060
void NegotiateCompletedCallback(NegotiateResult result, unsigned int gamesocket, sockaddr_in *remoteaddr, void *userdata)
{
	Displayf("Got NegotiateCompletedCallback - result=%d  gamesocket=%d  param=0x%08X", result, gamesocket, userdata);
	if (p_mcLobby && userdata == p_mcLobby) {
		((mcLobby *)userdata)->HandleNatCompleted(result, gamesocket, remoteaddr);
	} else {
		netAddress address;
		if (remoteaddr)
			address.Set(SwapBytes((unsigned int)remoteaddr->sin_addr.s_addr), SwapBytes(remoteaddr->sin_port));
		NETMGR->HandleNegotiateCompleted(result, address, userdata);
	}
}
