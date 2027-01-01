// The file name follows the class netIO, which is in messages of the exe (0x005E6E90 to 0x005E733F).
#include "net/netio.h"
#include "core/output.h"
#include "core/remote.h"
#include <stdio.h>
#include <string.h>
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>

unsigned short netIO::BroadcastPort;     // 0x008582D4
unsigned short netIO::Port;              // 0x008582D8
int netIO::State;                        // 0x008582DC
int netIO::Verbosity;                    // 0x008582E0
unsigned int netIO::Socket;              // 0x008582E4
netAddress netIO::LocalAddress;          // 0x0067461C
netAddress netIO::BroadcastAddress;      // 0x0067462C

// 0x005E6E90
const char *netAddress::GetString(char *buffer) const
{
	sprintf(buffer, "%d.%d.%d.%d:%d", Bytes[0], Bytes[1], Bytes[2], Bytes[3], GetPort());
	return buffer;
}

// 0x005E6EE0
void netIO::Init(unsigned short port, unsigned short broadcastPort)
{
	BroadcastAddress.Reset();
	LocalAddress.Reset();
	Port = port;
	BroadcastPort = broadcastPort;
	Socket = INVALID_SOCKET;
	State = STATE_CLOSED;
}

// 0x005E71D0
void netIO::Close()
{
	closesocket(Socket);
	CloseWinSock();
	State = STATE_CLOSED;
}

// 0x005E71F0
int netIO::Recv(netAddress *from, void *data, unsigned int size)
{
	if (size > MaxPacketSize) {
		Errorf("netIO::Recv - Max packet size is 512 bytes, not %d", size);
		return -1;
	}
	int length = sizeof(*from);
	int result = recvfrom(Socket, (char *)data, size, 0, (sockaddr *)from, &length);
	if (result == 0 || (result == SOCKET_ERROR && WSAGetLastError() == WSAEWOULDBLOCK))
		return 0;
	if (result == SOCKET_ERROR)
		Errorf("WSAGetLastError()=%d", WSAGetLastError());
	return result;
}

// 0x005E7270
int netIO::Send(const netAddress *to, const void *data, unsigned int size)
{
	if (size > MaxPacketSize) {
		Errorf("netIO::Send - Max packet size is 512 bytes, not %d", size);
		return -1;
	}
	if (to->GetIP() == LocalAddress.GetIP())
		Warningf("Why am I sending a message to myself???");
	int result = sendto(Socket, (const char *)data, size, 0, (const sockaddr *)to, sizeof(*to));
	if (result < 0)
		Errorf("netIO::Send - code %d", WSAGetLastError());
	return result;
}

// 0x005E7330
unsigned int netIO::GetSocket()
{
	return Socket;
}

// Here and not in peermanager.c: the compiler would know there which registers it keeps.
// 0x004BB570
bool IsNetworkAvailable()
{
	return true;
}
