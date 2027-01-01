// The rest of src/mcai/railnetworkio.cpp.
#include "mcai/railnetwork.h"
#include <float.h>
#include <math.h>
#include <string.h>
#include "core/new.h"
#include "core/output.h"
#include "data/asset.h"
#include "data/stream.h"
#include "data/tagfile.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "mcai/feedroadmanager.h"
#include "mcai/railneighbors.h"
#include "mcai/trafficcontrol.h"
#include "mcai/trafficlight.h"
#include "mcgame/mcdata.h"

// Not exact: 10 versions. Only the operands of the first product (z) are in the other order.
// Round 9: 5 variants: no change.
// 0x004FBC70
void aiRailNetwork::MarkCurves()
{
	for (int i = 0; i < NumRails; i++) {
		aiRail *rail = &Rails[i];
		Vector3 start = RAILNETWORK->GetNode(rail->StartNode)->Direction;
		Vector3 end = RAILNETWORK->GetNode(rail->EndNode)->Direction;
		if (acosf(end.Dot(start)) > PI / 32.0f)
			rail->Flags |= aiRail::FLAG_CURVE;
		else
			rail->Flags &= ~aiRail::FLAG_CURVE;
	}
}

// Not exact: 10 versions. Only the last loop is different: test [ebx + ecx + 0x1b] for [ecx + ebx + 0x1b].
// Round 9, 20 versions: GetNode(i), a pointer, a reference, an inline test, short i, a flags local, WaitNodes[NumWaitNodes++]: no change.
// 0x004FC600
bool aiRailNetwork::LoadNetwork(const char *city, bool lights)
{
	datTagFile file;
	if (strstr(city, ".aib")) {
		if (!file.Open(city))
			return false;
	} else {
		char folder[256];
		formatf(folder, sizeof(folder), "city/%s", city);
		if (!file.Open(folder, city, "aib"))
			return false;
	}

	enum {
		TAG_COUNTS = 0x4100,
		TAG_NODES,
		TAG_OLD_RAILS,
		TAG_ROAD,
		TAG_TRAFFIC_LIGHT,
		TAG_TRAFFIC_CONTROL,
		TAG_ROUTER,
		TAG_ROAD_2,
		TAG_HEADER,
		TAG_RAILS,
		TAG_TRAFFIC_LIGHT_2
	};
	int i;
	unsigned short tag;
	int size;
	bool hasCounts = false;
	short road = 0;
	short light = 0;
	short control = 0;
	while (file.NextTag(tag, size)) {
		switch ((short)tag) {
		case TAG_COUNTS:
			hasCounts = true;
			file.GetFile()->Read(&NumNodes, sizeof(NumNodes));
			if (NumNodes)
#line 244
				Nodes = NEW aiRailNode[NumNodes];

			file.GetFile()->Read(&NumRails, sizeof(NumRails));
			if (NumRails)
#line 249
				Rails = NEW aiRail[NumRails];

			file.GetFile()->Read(&NumRoads, sizeof(NumRoads));
			if (NumRoads)
#line 254
				Roads = NEW aiRoad[NumRoads];

			file.GetFile()->Read(&NumTrafficLights, sizeof(NumTrafficLights));
			if (NumTrafficLights)
#line 259
				TrafficLights = NEW aiTrafficLight[NumTrafficLights];

			file.GetFile()->Read(&NumTrafficControls, sizeof(NumTrafficControls));
			if (NumTrafficControls)
#line 264
				TrafficControls = NEW aiTrafficControl[NumTrafficControls];

			Displayf("Rail Network components:");
			Displayf("  Rails:    %d\n  Nodes:    %d\n  Roads:    %d\n  Lights:   %d\n  Controls: %d", NumRails, NumNodes, NumRoads,
				NumTrafficLights, NumTrafficControls);
			break;
		case TAG_HEADER:
			file.GetFile()->Read(Unknown04, sizeof(Unknown04));
			file.GetFile()->Read(&Flags, sizeof(Flags));
			break;
		case TAG_NODES:
			if (!hasCounts)
				return false;
			for (i = 0; i < NumNodes; i++) {
				file.GetFile()->Read(&Nodes[i].Position, sizeof(Nodes[i].Position));
				file.GetFile()->Read(&Nodes[i].Direction, sizeof(Nodes[i].Direction));
				file.GetFile()->Read(&Nodes[i].FirstRail, sizeof(Nodes[i].FirstRail));
				file.GetFile()->Read(&Nodes[i].NumRails, sizeof(Nodes[i].NumRails));
				file.GetFile()->Read(&Nodes[i].Flags, sizeof(Nodes[i].Flags));
			}
			break;
		case TAG_OLD_RAILS:
			Errorf("Old format rails - please re-export city");
			break;
		case TAG_RAILS:
			if (!hasCounts)
				return false;
			for (i = 0; i < NumRails; i++) {
				file.GetFile()->Read(&Rails[i].StartNode, sizeof(Rails[i].StartNode));
				file.GetFile()->Read(&Rails[i].EndNode, sizeof(Rails[i].EndNode));
				file.GetFile()->Read(&Rails[i].SpeedLimit, sizeof(Rails[i].SpeedLimit));
				file.GetFile()->Read(&Rails[i].Occupied, sizeof(Rails[i].Occupied));
				file.GetFile()->Read(&Rails[i].Length, sizeof(Rails[i].Length));
				file.GetFile()->Read(&Rails[i].Width, sizeof(Rails[i].Width));
				file.GetFile()->Read(&Rails[i].Left, sizeof(Rails[i].Left));
				file.GetFile()->Read(&Rails[i].Right, sizeof(Rails[i].Right));
				file.GetFile()->Read(&Rails[i].Road, sizeof(Rails[i].Road));
				file.GetFile()->Read(&Rails[i].Flags, sizeof(Rails[i].Flags));
				char unused;
				file.GetFile()->Read(&unused, sizeof(unused));
			}
			break;
		case TAG_ROAD:
			if (!hasCounts)
				return false;
			Roads[road].Load(file, 1);
			road++;
			break;
		case TAG_ROAD_2:
			if (!hasCounts)
				return false;
			Roads[road].Load(file, 2);
			road++;
			break;
		case TAG_TRAFFIC_LIGHT:
			if (!hasCounts)
				return false;
			TrafficLights[light].Load(file, 1, lights);
			light++;
			break;
		case TAG_TRAFFIC_LIGHT_2:
			if (!hasCounts)
				return false;
			TrafficLights[light].Load(file, 2, lights);
			light++;
			break;
		case TAG_TRAFFIC_CONTROL:
			if (!hasCounts)
				return false;
			TrafficControls[control].Load(file, 1);
			control++;
			break;
		case TAG_ROUTER:
			Router->Load(file);
			break;
		}
	}
	file.Close();

	CreateObstacles();
	NumWaitNodes = 0;
	for (i = 0; i < NumNodes; i++) {
		if (Nodes[i].Flags & aiRailNode::FLAG_CROSSING)
			NumWaitNodes++;
	}
	if (NumWaitNodes) {
#line 375
		WaitNodes = NEW aiWaitNode[NumWaitNodes];
		NumWaitNodes = 0;
		for (i = 0; i < NumNodes; i++) {
			if (Nodes[i].Flags & aiRailNode::FLAG_CROSSING) {
				WaitNodes[NumWaitNodes].Init(i);
				NumWaitNodes++;
			}
		}
	}
	Reset();
	InitRails();
	MarkCurves();
	MarkRoadsWithPeds();
	Test();
	SetRoadControls();
	FindNeighbors();
	Test();
	return true;
}
