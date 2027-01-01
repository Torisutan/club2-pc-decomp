// Functions of src/age/net/peer.c that are not EXACT yet; they need its includes and definitions.

// netPeer::UpdateTraffic: only the operand order of "rate * weight" differs in five of the eight places of the unrolled loop.
// Round 7 (7 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// 0x005E7460
void netPeer::UpdateTraffic(float seconds, const float *weights)
{
	float sent = (Traffic.BytesSent - Traffic.LastBytesSent) * (1.0f / seconds) * 0.008f;
	float received = (Traffic.BytesReceived - Traffic.LastBytesReceived) * (1.0f / seconds) * 0.008f;
	for (int i = 0; i < TrafficRates; i++) {
		Traffic.SendRates[i] = sent * (1.0f - weights[i]) + Traffic.SendRates[i] * weights[i];
		Traffic.ReceiveRates[i] = received * (1.0f - weights[i]) + Traffic.ReceiveRates[i] * weights[i];
	}
	Traffic.LastBytesSent = Traffic.BytesSent;
	Traffic.LastPacketsSent = Traffic.PacketsSent;
	Traffic.LastBytesReceived = Traffic.BytesReceived;
	Traffic.LastPacketsReceived = Traffic.PacketsReceived;
}
