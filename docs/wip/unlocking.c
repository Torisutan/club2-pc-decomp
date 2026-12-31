// The part of src/mcgame/unlocking.c that is not EXACT yet.
#include "mcgame/unlocking.h"

#include <string.h>
#include "core/output.h"
#include "mcgame/const.h"
#include "mcgame/mcdata.h"

extern const char *ConditionNames[];                      // 0x00673670

// 11 variants tried. The exe keeps a 0 in ebp for the whole function and stores it in all four places. This has id in ebx, stores the
// result of MakeId through it, and stores the two zeros of the first message as constants. With a constant 0 in place of id the code is
// right but for that register: the zeros are constants then.
// 0x0053EB20
void mcUnlocking::BuildCondition(Condition &condition, const char *type, const char *name) const
{
	int id = 0;
	int i;
	for (i = 0; i < NUM_CONDITIONS; i++)
		if (stricmp(type, ConditionNames[i]) == 0)
			break;
	if (i >= NUM_CONDITIONS) {
		Warningf("mcUnlocking: undefined type identifier for condition: >%s<. Using bogus default condition instead.", type);
		condition.Type = CONDITION_RACE;
		condition.Id = id;
		return;
	}
	condition.Type = i;
	switch (i) {
	case CONDITION_CITY:
		condition.Id = mcConfig::LookupCity(name);
		break;
	case CONDITION_HOOKMAN:
	case CONDITION_HOOKMAN_THIS_CAREER: {
		int city;
		int hookman;
		if (mcConfig::FindHookmanByName(name, city, hookman))
			id = MakeId(city, hookman);
		else
			Warningf("mcUnlocking::BuildCondition: hookman %s does not exist, using bogus default value instead.", name);
		condition.Id = id;
		break;
	}
	case CONDITION_RACE:
	case CONDITION_IN_RACE: {
		int city;
		int race;
		if (mcConfig::FindRace(name, city, race))
			id = MakeId(city, race);
		else
			Warningf("mcUnlocking::BuildCondition: race %s does not exist, using bogus default value instead.", name);
		condition.Id = id;
		break;
	}
	case CONDITION_CAR:
		condition.Id = mcConfig::LookupCar(name);
		break;
	default:
		Quitf("mcUnlocking::BuildCondition: unhandled condition type (switch statement)");
	}
}
