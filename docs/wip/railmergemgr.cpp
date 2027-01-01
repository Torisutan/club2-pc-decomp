// The rest of src/mcai/railmergemgr.cpp.
#include "mcai/railmerge.h"
#include "core/output.h"
#include "mcai/ambientvehicle.h"
#include "mcai/railnetwork.h"

// Not exact: retail adds 1 to numNodes after the rails are copied, ours before (3 lines). Not tried: numNodes++ in a statement of its own. The limit of 10 versions was reached.
// 0x004F6620
void aiMergeMgr::CreateNodes(atArray<aiMerge> &merges, int count)
{
	Nodes.SetCount(count);
	int numNodes = 0;
	for (int i = 0; i < merges.GetCount(); i++) {
		if (merges[i].GetNumRails() == aiMerge::NumRails) {
			Nodes[numNodes++].SetRails(merges[i]);
		}
	}
}

// Not exact: Exact as it is when CreateNodes, which is not exact yet, stands above it in the same file. 4 versions.
// 0x004F66C0
void aiMergeMgr::Init()
{
	atArray<aiMerge> merges;
	merges.SetCount(RAILNETWORK->NumNodes);
	int count = 0;
	FindMerges(merges, count);
	CreateNodes(merges, count);
	CreateMap();
}
