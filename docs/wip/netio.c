// Functions of src/age/net/netio.c that are not EXACT yet; they need its includes and definitions.

// netIO::Open: retail keeps port in the stack (loads its two bytes from there) and the 2 of AF_INET in ebp, ours keeps 0 in a register;
// the inet_addr and the bind branches are laid out the other way round, too. The moving limit of the loop is in retail as well.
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
	if (LocalAddress.IP == INADDR_NONE) {
		hostent *host = gethostbyname(name);
		if (host) {
			LocalAddress.Family = host->h_addrtype;
			memcpy(&LocalAddress.IP, host->h_addr_list[0], host->h_length);
		}
	} else {
		LocalAddress.Family = AF_INET;
	}

	// Meant to try ten ports, but the limit moves along with the port.
	netAddress address;
	for (unsigned short port = Port; port < port + 10; port++) {
		address.SetPort(port);
		if (bind(Socket, (sockaddr *)&address, sizeof(address)) != SOCKET_ERROR) {
			char string[32];
			LocalAddress.Set(LocalAddress.GetIP(), port);
			Displayf("I am at %s", LocalAddress.GetString(string));
			break;
		}
		if (port == port + 9) {
			Errorf("bind failed");
			closesocket(Socket);
			CloseWinSock();
			State = STATE_FAILED;
			return false;
		}
		Warningf("Failed to bind on port %d", port);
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
