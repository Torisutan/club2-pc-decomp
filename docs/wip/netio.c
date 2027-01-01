// Functions of src/age/net/netio.c that are not EXACT yet; they need its includes and definitions.

// netIO::Open: 59 lines (177 before round 11), one cause: retail keeps port in the stack at [esp + 0x10] and only its high byte in bl, for the swap before
// bind and the one after it; ours keeps port in ebx. Everything else agrees. The moving limit of the loop is in retail as well.
// Round 11 (9 variants): sockaddr_in with memset in place of netAddress, the order of the branches and separate tests of the two options solved the rest.
// Without effect on port: declared before the loop, the swap written out, with char locals or the other way round; through a byte pointer: worse.
// 0x005E6F50
bool netIO::Open(int)
{
	InitWinSock();
	Socket = socket(AF_INET, SOCK_DGRAM, 0);
	if (Socket == INVALID_SOCKET) {
		CloseWinSock();
		State = STATE_FAILED;
		return false;
	}

	char name[64];
	gethostname(name, sizeof(name));
	LocalAddress.IP = inet_addr(name);
	if (LocalAddress.IP != INADDR_NONE) {
		LocalAddress.Family = AF_INET;
	} else {
		hostent *host = gethostbyname(name);
		if (host) {
			LocalAddress.Family = host->h_addrtype;
			memcpy(&LocalAddress.IP, host->h_addr_list[0], host->h_length);
		}
	}

	// Meant to try ten ports, but the limit moves along with the port.
	sockaddr_in address;
	memset(&address, 0, sizeof(address));
	address.sin_family = AF_INET;
	address.sin_addr.s_addr = INADDR_ANY;
	for (unsigned short port = Port; port < port + 10; port++) {
		address.sin_port = SwapBytes(port);
		if (bind(Socket, (sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) {
			if (port == port + 9) {
				Errorf("bind failed");
				closesocket(Socket);
				CloseWinSock();
				State = STATE_FAILED;
				return false;
			}
			Warningf("Failed to bind on port %d", port);
		} else {
			char string[32];
			LocalAddress.Set(LocalAddress.GetIP(), port);
			Displayf("I am at %s", LocalAddress.GetString(string));
			break;
		}
	}

	int broadcast = 1;
	if (setsockopt(Socket, SOL_SOCKET, SO_BROADCAST, (char *)&broadcast, sizeof(broadcast)) == SOCKET_ERROR) {
		closesocket(Socket);
		CloseWinSock();
		State = STATE_FAILED;
		return false;
	}
	unsigned long nonBlocking = 1;
	if (ioctlsocket(Socket, FIONBIO, &nonBlocking) == SOCKET_ERROR) {
		closesocket(Socket);
		CloseWinSock();
		State = STATE_FAILED;
		return false;
	}
	BroadcastAddress.Set(INADDR_BROADCAST, BroadcastPort);
	State = STATE_OPEN;
	return true;
}
