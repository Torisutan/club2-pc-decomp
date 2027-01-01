// aiPathFind::CalcRoadList, 10 variants. 3 lines of 197 differ: at the return in the error case retail has inc edi, mov eax, edi, ours
// lea eax, [edi + 1].
// Looks from both ends and takes the way with fewer roads.
// 0x004BA320
int aiPathFind::CalcRoadList(aiRoad *from, aiRoad *to, float speed, bool unknown00, int first, bool all, bool quitOnError)
{
	int i;
	Found->Clear();
	Found2->Clear();
	Last = -1;

	aiSteerSegment start;
	start.Copy(Segments[first]);
	aiSteerSegment end;
	end.SetRoad(to, speed, unknown00);
	Segments[first].Copy(end);
	CRLRecurse(from, first, first, all);
	int last = Last;
	Segments[first].Copy(start);
	if (last != -1) {
		for (i = 0; i <= last - first; i++)
			Found2[first + i].Copy(Found[last - i]);
		Found2[first].Copy(start);
	}

	Last = -1;
	CRLRecurse(to, first, first, all);
	int found = Last;
	if (found == -1 && last == found) {
		Errorf("aiStateDrive:UpdateSegmentBufsfer - didn't find road route between isects");
		if (quitOnError)
			Quitf("aiPathFind:CalcRoadList - calc road list failed, isect 'ukn' to '%s' %d", to->Name, RAILNETWORK->GetIndex(to));
		Segments[first + 1].SetRoad(to, speed, unknown00);
		first += 1;
		return first;
	}
	if (last != -1 && (found == -1 || found >= last)) {
		for (i = first; i <= last; i++)
			Segments[i] = Found2[i];
		Last = last;
	} else {
		for (i = first; i <= found; i++)
			Segments[i] = Found[i];
		Last = found;
	}
	Segments[Last].SetRoad(to, speed, unknown00);
	return Last;
}
