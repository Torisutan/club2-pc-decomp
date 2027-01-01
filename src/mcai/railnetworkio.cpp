// The file name, LoadRailNetworkOverrides, LoadOverridenRoad and the names of the three tests are from texts in the exe; the other
// names are ours.
#include "mcai/railnetwork.h"

#include <float.h>

#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railneighbors.h"
#include "mcai/trafficcontrol.h"
#include "mcgame/mcdata.h"

// Writes what is wrong with the rails to the log. It has no members.
class aiRailNetworkTest {
public:
	bool Test();

private:
	void OutletTest();
	void BypassedIntersectionTest();
	void PedOnlyRoadNeighborTest();
};

// 0x004FBAC0
void aiRailNetwork::SetNumPlayers(int count)
{
	FeedRoads->NumPlayers = count;
}

// 0x004FBAD0
void aiRailNetwork::Update()
{
	for (int i = 0; i < NumTrafficControls; i++)
		TrafficControls[i].Update(datTimeManager::GetSeconds());
	Unknown64++;
	bool even = !(Unknown64 & 1);
	if (even)
		FeedRoads->Update();
}

// 0x004FBB20
void aiRailNetwork::SetPlayer(int index, const Matrix34 &matrix, float speed)
{
	FeedRoads->SetPlayer(index, matrix, speed);
}

// 0x004FBB50
int aiRailNetwork::FindRoadAt(const Vector3 &position)
{
	Vector2 place(position.x, position.z);
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	int count = RAILNETWORK->NumRoads;
	for (int i = 0; i < count; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		float distance = road->Center.Dist(place);
		if (distance < road->GetRadius() && distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
	}
	return nearest;
}

// 0x004FBBE0
int aiRailNetwork::FindNearestRoad(const Vector3 &position)
{
	Vector2 place(position.x, position.z);
	float nearestDistance = FLT_MAX;
	int nearest = -1;
	int count = RAILNETWORK->NumRoads;
	for (int i = 0; i < count; i++) {
		float distance = RAILNETWORK->GetRoad(i)->Center.Dist(place);
		if (distance < nearestDistance) {
			nearestDistance = distance;
			nearest = i;
		}
	}
	return nearest;
}

// 0x004FBD30
void aiRailNetwork::FindNeighbors()
{
	aiRailNeighbors neighbors;
	neighbors.Find();
}

// 0x004FBD50
void aiRailNetwork::MarkRoadsWithPeds()
{
	for (int i = 0; i < NumRails; i++) {
		const aiRail *rail = &Rails[i];
		if (rail->Flags & aiRail::FLAG_4) {
			aiRoad *road = GetRoad(rail->Road);
			if (!(road->Flags & aiRoad::FLAG_PEDS))
				road->Flags = aiRoad::FLAG_PEDS;
		}
	}
}

// 0x004FBDA0
bool aiRailNetwork::IsStart(const aiRailNode *node)
{
	if (!node->NumRails)
		return false;
	const aiRail *rail = &Rails[node->FirstRail];
	if (rail->Flags & aiRail::FLAG_SIDEWALK)
		return false;
	const aiRoad *road = GetRoad(rail->Road);
	for (int i = 0, count = road->NumRails; i < count; i++) {
		if (node == GetNode(Rails[road->Rails[i]].EndNode))
			return false;
	}
	return true;
}

// 0x004FBE20
void aiRailNetworkTest::OutletTest()
{
	int numRails = RAILNETWORK->NumRails;
	for (unsigned short i = 0; i < numRails; i++) {
		const aiRail *rail = RAILNETWORK->GetRail(i);
		unsigned short count = 0;
		const aiRail *outlets = RAILNETWORK->GetRails(rail->EndNode, count);
		for (int j = 0; j < count; j++) {
			const aiRail *outlet = &outlets[j];
			if (outlet->Flags & aiRail::FLAG_SIDEWALK)
				continue;
			if (outlet->StartNode != rail->EndNode)
				Displayf("Road %d,  rail %d nRail has illegal outlet rail %d nRailOut", rail->Road, i, j);
			if (outlet == rail)
				Displayf("Road %d, rail %d(%p) nRail has ITSELF as an outlet rail %p", rail->Road, i, rail, outlet);
			if (outlet->EndNode == rail->StartNode)
				Displayf("Road %d, rail %d nRail has a Duplicate as an outlet rail %d ", rail->Road, i, j);
		}
	}
}

// 0x004FBF00
void aiRailNetworkTest::BypassedIntersectionTest()
{
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		if (road->Type != aiRoad::TYPE_INTERSECTION)
			continue;
		for (int j = 0; j < road->NumNeighbors; j++) {
			int from = road->Neighbors[j];
			const aiRoad *fromRoad = RAILNETWORK->GetRoad(from);
			for (int k = 0; k < road->NumNeighbors; k++) {
				int to = road->Neighbors[k];
				const aiRoad *toRoad = RAILNETWORK->GetRoad(to);
				if (RAILNETWORK->IsNeighbor(fromRoad, toRoad)) {
					Errorf("BypassedIntersectionTest - failed, (%d -> %d) bypasses %d (%s)", from, to, i, road->Name);
					Errorf("  (%s) is at (%f,%f)", road->Name, road->Center.x, road->Center.y);
				}
			}
		}
	}
}

// 0x004FC010
void aiRailNetworkTest::PedOnlyRoadNeighborTest()
{
	for (int i = 0; i < RAILNETWORK->NumRoads; i++) {
		const aiRoad *road = RAILNETWORK->GetRoad(i);
		bool isPedOnly = road->IsPedOnly();
		for (int j = 0; j < road->NumNeighbors; j++) {
			int index = road->Neighbors[j];
			const aiRoad *neighbor = RAILNETWORK->GetRoad(index);
			bool isNeighborPedOnly = neighbor->IsPedOnly();
			if (isPedOnly && !isNeighborPedOnly || !isPedOnly && isNeighborPedOnly)
				Errorf("PedOnlyRoadNeighborTest - failed, (%d (%s) -> %d (%s))", i, road->Name, index, neighbor->Name);
		}
	}
}

// 0x004FC130
bool aiRailNetwork::LoadOverridenRoad(datBaseTokenizer &tokenizer)
{
	Vector3 center;
	Vector3 direction(1.0f, 0.0f, 0.0f);
	float leftRadius, rightRadius;
	int index;
	if (tokenizer.CheckIToken("Ellipse")) {
		index = tokenizer.GetInt();
		tokenizer.GetVector(center);
		tokenizer.GetVector(direction);
		leftRadius = tokenizer.GetFloat();
		rightRadius = tokenizer.GetFloat();
	} else {
		index = tokenizer.GetInt();
		tokenizer.GetVector(center);
		rightRadius = leftRadius = tokenizer.GetFloat();
	}
	int road = FindRoadAt(center);
	if (road != index) {
		if (road != -1)
			Warningf("%d road has changed to %d ", index, road);
		else
			Warningf("%d road not found in LoadOverridenRoad", index);
	}
	if (road != -1) {
		GetRoad(road)->SetEllipse(center, direction, leftRadius, rightRadius);
		return true;
	}
	Warningf("%d road is no longer valid", index);
	return false;
}

// 0x004FC2B0
void aiRailNetwork::LoadTrafficControls()
{
	char folder[128];
	formatf(folder, sizeof(folder), "tune/race/%s", CityNames[CurrentRace.City]);
	Stream *stream = ASSETP->Open(folder, CurrentRace.RaceName, "tlc", false, true);
	if (stream) {
		datAsciiTokenizer tokenizer;
		tokenizer.Init(CurrentRace.RaceName, stream);
		int count = tokenizer.MatchInt("numTrafficControls");
		for (int i = 0; i < count; i++) {
			tokenizer.GetDelimiter("{");
			aiTrafficControl *control = GetTrafficControl(tokenizer.MatchInt("trafficControlID"));
			control->CrossTraffic = tokenizer.MatchInt("crossTrafficEnabled");
			control->GreenPeriod = tokenizer.MatchFloat("greenPeriod");
			control->ForcedGreenLight = tokenizer.MatchInt("forcedGreenLightID");
			control->ForceGreenTimer = tokenizer.MatchFloat("forceGreenTimer");
			tokenizer.GetDelimiter("}");
		}
		stream->Close();
	}
}

// 0x004FC3E0
bool aiRailNetworkTest::Test()
{
	Displayf("Starting Rail Validity Test");
	bool valid = true;
	int numRails = RAILNETWORK->NumRails;
	for (unsigned short i = 0; i < numRails; i++) {
		const aiRail *rail = RAILNETWORK->GetRail(i);
		const aiRoad *road = RAILNETWORK->GetRoad(rail->Road);
		if (!road->HasRail(rail))
			valid = false;
	}
	if (valid)
		Displayf("All Rails are Valid");
	OutletTest();
	BypassedIntersectionTest();
	PedOnlyRoadNeighborTest();
	Displayf("End Rail Validity Test");
	return valid;
}

// 0x004FC480
bool aiRailNetwork::LoadRailNetworkOverrides(const char *city)
{
	char folder[] = "tune/race";
	Stream *stream = ASSETP->Open(folder, city, "override", false, true);
	if (!stream) {
		Warningf("aiRailNetwork::LoadRailNetworkOverrides - Override file not found '%s'", city);
		return false;
	}
	datAsciiTokenizer tokenizer;
	tokenizer.Init(city, stream);
	tokenizer.MatchIToken("NumIntersectionRoad");
	int count = tokenizer.GetInt();
	if (count > 0) {
		tokenizer.MatchIToken("IntersectionRoad");
		tokenizer.MatchIToken("{");
		for (int i = 0; i < count; i++)
			LoadOverridenRoad(tokenizer);
		tokenizer.MatchIToken("}");
	}
	stream->Close();
	return true;
}

// 0x004FC580
void aiRailNetwork::SetRoadControls()
{
	RoadControls.SetCount(NumRoads);
	for (int i = 0; i < RoadControls.GetCount(); i++)
		RoadControls[i] = 0xff;
	for (short control = 0; control < NumTrafficControls; control++) {
		const aiTrafficControl *trafficControl = GetTrafficControl(control);
		RoadControls[trafficControl->Intersection] = control;
	}
}

// 0x004FC5F0
void aiRailNetwork::Test()
{
	aiRailNetworkTest test;
	test.Test();
}

// 0x004FCC90
bool aiRailNetwork::Load(const char *city, bool overrides, bool lights)
{
	LoadNetwork(city, lights);
	if (!overrides) {
		Warningf(" Not Loading Road Overrides ");
		return true;
	}
	LoadRailNetworkOverrides(city);
	return true;
}
