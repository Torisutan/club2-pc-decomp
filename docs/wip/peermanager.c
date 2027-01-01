// Functions of src/age/net/peermanager.c that are not EXACT yet; they need its includes and definitions.

#include "../../../docs/wip/binheap.h"

// netPeerManager::UpdateTraffic: two x87 instructions of the first loop come later than in retail (the order of fsub, add and fld).
// Round 7 (10 variants): weights[rate] stored after the SendRates line: 3 lines in place of 4.
// Round 11 (7 variants): 1 - weight in a local, the terms the other way round: the same 4 lines; weights[rate] read again, powf, a chained assignment: worse.
// 0x005E3C10
void netPeerManager::UpdateTraffic()
{
	if (LastTime < Time && LastTime) {
		float seconds = (Time - LastTime) * 0.001f;
		float weights[TrafficRates];
		float sent = (Traffic.BytesSent - Traffic.LastBytesSent) * (1.0f / seconds) * 0.008f;
		float received = (Traffic.BytesReceived - Traffic.LastBytesReceived) * (1.0f / seconds) * 0.008f;
		for (unsigned int rate = 0; rate < TrafficRates; rate++) {
			float weight = pow(0.5, seconds / RateTimes[rate]);
			weights[rate] = weight;
			Traffic.SendRates[rate] = sent * (1.0f - weight) + Traffic.SendRates[rate] * weight;
			Traffic.ReceiveRates[rate] = received * (1.0f - weight) + Traffic.ReceiveRates[rate] * weight;
		}
		for (int i = 0; i < MaxPeers; i++)
			UpdatePeerTraffic(i, seconds, weights);
		Traffic.LastBytesSent = Traffic.BytesSent;
		Traffic.LastPacketsSent = Traffic.PacketsSent;
		Traffic.LastBytesReceived = Traffic.BytesReceived;
		Traffic.LastPacketsReceived = Traffic.PacketsReceived;
	}
}

// netPeerManager::SendRefusal: the store of the first PeerIndex = 0 comes one instruction later than in retail.
// Round 7 (10 variants): With Size before Command in the constructor of netQuitPacket 2 lines are left: PeerIndex is stored one place
// late.
// Round 11 (10 variants): constructor of netQuitPacket with Size first, with an initialiser list, with the reason as parameter, the base constructor with
// Size or Ack at other places: 2 lines at best. Retail stores PeerIndex between Ack and Sequence.
// 0x005E4B80
bool netPeerManager::SendRefusal(const netAddress &address, int reason)
{
	netQuitPacket packet;
	packet.Reason = reason;
	return SendToAddress(address, &packet) > 0 ? true : false;
}

// netPeerManager::CheckUnreliable: retail pushes esi before the first test, ours only where it is needed.
// Round 7 (4 variants): Retail pushes esi only after the first test. else, a negated test and nested tests are worse.
// Round 11 (4 variants): both tests in one condition (same), expected before the first test, a bool for the host, peer != 0 first (worse).
// 0x005E51D0
bool netPeerManager::CheckUnreliable(netPacket *packet, int peer)
{
	unsigned int number = GetSequenceNumber(packet->Sequence);
	if (number == 0) {
		if (peer == 0) {
			Warningf("Received unreliable packet with sequence of 0 from Host.  NOT ignoring...");
			return true;
		}
		Warningf("Received unreliable packet with sequence of 0 from peer %d.  Ignoring...", peer);
		return false;
	}
	unsigned int &expected = Peers[peer].ExpectedUnreliable;
	if (expected > number) {
		if (netIO::Verbosity >= 1)
			Warningf("Received out-of-order or redundant unreliable packet from %d [got %d, expected %d]", peer, number, expected);
		return true;
	}
	if (expected + AcceptedSequences < number) {
		if (netIO::Verbosity >= 1)
			Warningf("Received unreliable packet way too far ahead from %d [got %d, expected %d]", peer, number, expected);
		return false;
	}
	expected = number + 1;
	return true;
}

// netPeerManager::ProcessAck: base and index are swapped in the addresses of Peers[peer].
// Round 7 (6 variants): Base and index of Peers[peer] are swapped. Inline getters, pointer arithmetic and a local for the mask change
// nothing.
// Round 11 (8 variants): three separate returns, everything inside one if, the first number in a local, peer unsigned, peer + Peers, >=: none changes the addresses.
// 0x005E6690
void netPeerManager::ProcessAck(unsigned int ack, int peer)
{
	if (!(ValidMask & (1 << peer)) || ack == 0 || ack <= Peers[peer].AckReceived)
		return;
	if (ack > Peers[peer].ReliableSent) {
		Warningf("netPeerManager::ProcessAck() - received ACK of %d though we've only sent up to %d", ack, Peers[peer].ReliableSent);
		return;
	}
	for (unsigned int number = Peers[peer].AckReceived + 1; number <= ack; number++) {
		if (Peers[peer].SendQueue.GetCount() == 0) {
			Warningf("netPeerManager::ProcessAck - Received duplicate ACK from peer %d for packet %d?", peer, number);
			break;
		}
		netSendQueue::Node *node = Peers[peer].SendQueue.Find(netSendEntry(0, number | 0x80000000));
		if (!node) {
			Warningf("netPeerManager::ProcessAck - Received duplicate ACK from peer %d for packet %d?", peer, number);
		} else {
			node->Data.Buffer->Release();
			Peers[peer].SendQueue.Remove(node);
		}
	}
	Peers[peer].AckReceived = ack;
}

// netPeerManager::UpdateOutgoing: retail inlines atBinHeap::Insert (with Swap) here, for us the call is nested too deep; with it
// inlined, other registers remain.
// Sends the next packet that waits for each peer, or an ACK if there is none.
// Round 11 (4 variants): a for loop with break (RemoveFirst is called then, too), T by value in Insert, ?: in GetFirst: worse.
// 0x005E63E0
void netPeerManager::UpdateOutgoing()
{
	for (int i = 0; i < MaxPeers; i++) {
		if (!(ValidMask & (1 << i)))
			continue;
		netPeer &peer = Peers[i];
		int sent = 0;
		if (peer.SendQueue.GetCount() == 0 || peer.SendQueue.GetFirst()->Priority > Time + SendWindow) {
			if (peer.Expected > 1 && peer.Expected - peer.Acked > 1) {
				peer.Acked = peer.Expected - 1;
				SendAck(i, peer.Acked);
			}
			continue;
		}
		while (sent < 1 && peer.SendQueue.GetCount() != 0 && peer.SendQueue.GetFirst()->Priority <= Time + SendWindow) {
			netSendEntry entry = peer.SendQueue.GetFirst()->Data;
			netPacket *packet = &entry.Buffer->Packet;
			packet->SetSequence(entry.Sequence);
			peer.UpdateAck();
			packet->Ack = peer.Acked;
			int result = SendToPeer(&peer, packet);
			if (result > 0) {
				NetDebugf("Sent %s", GetPacketName(packet->Command));
				unsigned int time = 0;
				peer.SendQueue.RemoveFirst(time, entry);
				if (IsReliable(entry.Sequence))
					peer.SendQueue.Insert(time + ResendDelay, entry);
				else
					entry.Buffer->Release();
			} else {
				Warningf("netPeerManager::UpdateOutgoing() - dropped packet of type %s to peer %d - result=%d", GetPacketName(packet->Command), i, result);
			}
			sent++;
		}
	}
}
