// Not exact yet. It belongs in src/mcgame/mcdata.cpp, at its address.

// The exe returns false right after the first test, the other tests jump back to it, and the last one is a setne; ours puts the return of
// false at the end. 10 variants tried (one expression, one if for each, nested, the conditional operator, a local variable).
// 0x00539FD0
bool mcConfig::IsAllOpen()
{
	return AllRacesOpen && AllCitiesOpen && AllVehiclesOpen && AllCustomizationOpen && AllAbilitiesOpen;
}
