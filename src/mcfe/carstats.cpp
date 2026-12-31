// The file name is in the exe. The names of the members are ours.
#include "mcfe/carstats.h"

// 0x004484F0
void mcFeCarStats::AddVehicle(const char *name, int vehicle)
{
	Vehicles[NumVehicles].Name = name;
	Vehicles[NumVehicles].Id = vehicle;
	NumVehicles++;
}
