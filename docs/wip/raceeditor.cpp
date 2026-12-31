// Not exact yet, so not part of src/. Belongs into src/mcraceed/raceeditor.cpp, each at the place of its address.

// The frame differs: ours is aligned to 8 bytes (and esp, -8), retail's is not, so all offsets and registers differ. The instructions and
// their order are the same but for one product. Without one of the four Normalize calls ours is not aligned either. That position is a
// Vector2 by value is proven by the exact caller, 0x0040F990.
// Also tried: asinf once after the branches, a copy of the point, way with Set, distance and angle outside the loop, Dist before Normalize.
// Goes to the nearest point in a direction. The further from that direction, the higher the cost.
// 0x0040C590
void mcRaceEditor::MovePoint(int direction, Vector2 position)
{
	int nearestPoint = CurrentPoint;
	Points[nearestPoint].ToggleSelected();
	float nearest = 100000.0f;
	for (int i = 0; i < NumPoints; i++) {
		if (Points[i].Placed && NumOpponents > 0)
			continue;
		float x = Points[i].ScreenPosition.x;
		float y = Points[i].ScreenPosition.y;
		float distance, angle;
		if (direction == MOVE_LEFT) {
			if (!((int)x < (int)position.x))
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.29578f;
		} else if (direction == MOVE_RIGHT) {
			if (!((int)x > (int)position.x))
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.29578f;
		} else if (direction == MOVE_UP) {
			if (!((int)position.y > (int)y))
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.x) * 57.29578f;
		} else if (direction == MOVE_DOWN) {
			if (!((int)position.y < (int)y))
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.x) * 57.29578f;
		} else {
			continue;
		}
		float cost = (fabsf(angle) * 0.1f + 1.0f) * distance;
		if (cost < nearest) {
			nearest = cost;
			nearestPoint = i;
		}
	}
	Sound->SetSound("ui:locked");
	Sound->Play();
	if (nearestPoint >= 0) {
		Points[nearestPoint].ToggleSelected();
		CurrentPoint = nearestPoint;
		const Vector2 &cursor = Points[nearestPoint].ScreenPosition;
		Cursor = cursor;
	}
}

// One register differs: retail has the intersection in eax for GetRoad, this in edx.
// Tried: a local for the intersection, a pointer or a const reference to the point, a const road, position at the top.
// 0x0040E3D0
void mcRaceEditor::FUN_0040e3d0(mcCheckpoint *checkpoint, int index)
{
	mcRacePoint &point = Points[FUN_0040dfe0(index)];
	if (point.Placed) {
		checkpoint->SetUnknown100(point.Unknown2C);
		checkpoint->SetRadius(point.Radius);
		checkpoint->SetHeight(point.Height);
		checkpoint->SetArrowHeight(point.ArrowHeight);
		checkpoint->SetPosition(point.Position);
	} else {
		aiRoad *road = RAILNETWORK->GetRoad(point.Intersection);
		Vector3 position;
		position.x = road->Center.x;
		position.z = road->Center.y;
		position.y = RAILNETWORK->GetNode(RAILNETWORK->GetRail(road->Rails[0])->StartNode)->Position.y;
		float radius = road->LeftRadius * 1.3f;
		if (radius > 30.0f)
			checkpoint->SetUnknown100(28.0f);
		else
			checkpoint->SetUnknown100(road->LeftRadius);
		checkpoint->SetRadius(radius);
		checkpoint->SetPosition(position);
	}
	checkpoint->DifferentHeight = point.DifferentHeight;
	checkpoint->SetHeight(300.0f);
	checkpoint->Time = (float)point.Time;
	checkpoint->Marker.Checkpoint = checkpoint;
}

// Retail calls mcRaceWay::Create (0x0040BD70); here the compiler expands it, which also changes the registers before it.
// With a Create that is only declared the instructions are the same, but retail has steps in ebp and we have count there.
// Tried: a method of mcRaceStep that sets all four members (in one or both places; closer, but Create is still expanded), getters for them,
// count before result.
// Finds the way from the last checkpoint to one of the points, the one that is reached first. Returns which.
// 0x00411B80
int mcRaceEditor::FindWay(int way, int numTargets, const int *targets, int from, const int *done)
{
	int result = 0;
	int count = RAILNETWORK->NumRoads + Race->NumPathFindingShortcuts;
#line 4597
	mcRaceStep *steps = NEW mcRaceStep[count];
	int current = Points[from].Intersection;
	steps[current].Node = current;
	steps[current].Active = true;
	steps[current].Previous = -1;
	steps[current].Length = -1.0f;
	Unknown2C8 = false;
	do {
		StepFrom(current, steps);
		steps[current].Active = false;
		for (int i = 0; i < numTargets; i++) {
			if (done[i] == 0 && steps[Points[targets[i]].Intersection].Active) {
				result = i;
				Unknown2C8 = true;
			}
		}
		float nearest = -1.0f;
		for (int j = 0; j < count; j++) {
			if (steps[j].Active) {
				float length = steps[j].Length;
				if (length < nearest || nearest == -1.0f) {
					nearest = length;
					current = j;
				}
			}
		}
	} while (!Unknown2C8);

	int last = steps[Points[targets[result]].Intersection].Previous;
	int numSteps = 1;
	while (last >= 0) {
		last = steps[last].Previous;
		numSteps++;
	}
	Ways[way].Create((unsigned short)numSteps);
	Ways[way].NumSteps = numSteps;
	int index = Points[targets[result]].Intersection;
	for (int k = (unsigned short)numSteps - 1; k >= 0; k--) {
		mcRaceStep &step = Ways[way].Steps[k];
		step.Node = steps[index].Node;
		step.Previous = steps[index].Previous;
		step.Length = steps[index].Length;
		step.Active = steps[index].Active;
		index = steps[index].Previous;
	}
	delete[] steps;
	return result;
}

// Two instructions are in another order: retail has the lea for name before the push of "red".
// Tried: 0 for false, a pointer to name, stream declared before.
// 0x00411EC0
void mcRaceEditor::SaveRace(const mcEditorRace &race)
{
	char path[128];
	GetUserdataFolder(path, sizeof(path));
	char name[256];
	switch (EditorCity) {
	case mcRaceConfig::CITY_LA:
		formatf(name, sizeof(name), "%s/%sLA%d", path, ProfileName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_PARIS:
		formatf(name, sizeof(name), "%s/%sParis%d", path, ProfileName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_TOKYO:
		formatf(name, sizeof(name), "%s/%sTokyo%d", path, ProfileName, EditorRaceIndex);
		break;
	default:
		return;
	}
	Stream *stream = ASSETP->Create(name, "red", false);
	if (stream) {
		datBinTokenizer tokenizer;
		tokenizer.Init("myRace", stream);
		stream->Write(&race, sizeof(race));
		stream->Close();
	}
}

// All instructions are right, only places on the stack differ: retail has the first point there after the one for SetScreenPosition.
// Tried: point with Set, declared before map, map with its constructor, point passed itself, two floats in place of point.
// Finds out where the points are on the screen.
// 0x0040EEF0
bool mcRaceEditor::PlacePoints()
{
	const char *city = CityNames[NextRace.City];
	char name[256];
	formatf(name, sizeof(name), "%s_dim", city);
	Stream *stream = ASSETP->Open("tune/raceed", name, "dim", false, true);
	float width = 0.0f;
	float height = 0.0f;
	if (stream) {
		datAsciiTokenizer tokenizer;
		tokenizer.Init(city, stream);
		tokenizer.MatchToken("cityMinX:");
		CityMinX = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMinZ:");
		CityMinZ = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMaxX:");
		CityMaxX = tokenizer.GetFloat();
		tokenizer.MatchToken("cityMaxZ:");
		CityMaxZ = tokenizer.GetFloat();
		width = CityMaxX - CityMinX;
		height = CityMaxZ - CityMinZ;
		stream->Close();
	}
	float scale = 0.0f;
	if (EditorCity == mcRaceConfig::CITY_LA) {
		MapSize = 358;
		scale = 358.0f / 512.0f;
		MapOffset.Set(MapOffsetLA.x, MapOffsetLA.y);
	} else if (EditorCity == mcRaceConfig::CITY_PARIS) {
		MapSize = 333;
		scale = 333.0f / 512.0f;
		MapOffset.Set(MapOffsetParis.x, MapOffsetParis.y);
	} else if (EditorCity == mcRaceConfig::CITY_TOKYO) {
		MapSize = 333;
		scale = 333.0f / 512.0f;
		MapOffset.Set(MapOffsetTokyo.x, MapOffsetTokyo.y);
	}
	Displayf("Map offset is now: %d, %d", (int)MapOffset.x, (int)MapOffset.y);
	MapScaleX = 512.0f / width;
	MapScaleZ = 512.0f / height;
	int count = 0;
	for (int i = 0; i < NumPoints; i++) {
		Vector2 map;
		map.x = Points[i].Position.x;
		map.y = Points[i].Position.z;
		map.x = (map.x - CityMinX) * MapScaleX;
		map.y = (map.y - CityMinZ) * MapScaleZ;
		map.Scale(scale);
		Vector2 point(map.x + MapOffset.x, map.y + MapOffset.y);
		Points[count++].SetScreenPosition(Vector2(point.x, point.y));
		if (point.x < MapLeft)
			MapLeft = point.x;
		if (point.x > MapRight)
			MapRight = point.x;
		if (MapTop > point.y)
			MapTop = point.y;
		if (MapBottom < point.y)
			MapBottom = point.y;
		if (count == 1) {
			Points[0].ToggleSelected();
			CurrentPoint = 0;
			Cursor.Set(Points[0].ScreenPosition);
		}
	}
	return true;
}

// Only two registers differ: retail has the current point in ebx and the place in the loops in ebp, here it is the other way around.
// Tried: one i for both loops, a pointer to the point, no other, next inside the if.
// Gives the current checkpoint a later or an earlier place in the order.
// 0x00412870
void mcRaceEditor::MoveCheckpoint(short step)
{
	mcRacePoint &point = Points[CurrentPoint];
	short checkpoint = point.Checkpoint;
	short next = checkpoint + step;
	if (checkpoint >= 0) {
		if (next >= 0 && step < 0) {
			for (int i = 0; i < NumPoints; i++) {
				mcRacePoint &other = Points[i];
				if (other.Checkpoint == next) {
					other.Checkpoint++;
					other.Scale = 4.0f;
					Checkpoints[other.Checkpoint] = i;
				}
			}
			point.Checkpoint = next;
			point.Scale = 4.0f;
			Checkpoints[next] = CurrentPoint;
		} else if (next < mcRacePoint::GetCount() && step > 0) {
			for (int i = 0; i < NumPoints; i++) {
				mcRacePoint &other = Points[i];
				if (other.Checkpoint == next) {
					other.Checkpoint--;
					other.Scale = 4.0f;
					Checkpoints[other.Checkpoint] = i;
				}
			}
			point.Checkpoint = next;
			point.Scale = 4.0f;
			Checkpoints[next] = CurrentPoint;
		}
	}
	if (ShowWays)
		FindWays();
}

// The part for races without an order is right. In the other one retail keeps index in a register during the search and stores it
// after the loop, and goes through the points with a pointer; our compiler stores index at every step.
// Tried: the call after the loop with a test of index, index declared before the loops, a copy of i for the call (then the search is like
// retail, but index is not stored when nothing is found), a reference to the point.
// Finds the ways between the checkpoints. In a race without an order each way leads to the checkpoint that is the nearest then.
// 0x004125B0
void mcRaceEditor::FindWays()
{
	if (NumOpponents && mcRacePoint::GetCount() > 1) {
		delete[] Ways;
		if (NumLaps > 1) {
			int count = mcRacePoint::GetCount();
#line 2277
			Ways = NEW mcRaceWay[count];
		} else {
			int count = mcRacePoint::GetCount() - 1;
#line 2279
			Ways = NEW mcRaceWay[count];
		}
		int way = 0;
		if (RaceType != 7 && RaceType != 8 && RaceType != 9) {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			int count = mcRacePoint::GetCount() - 2;
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
			int from = FUN_0040dfe0(0);
			for (; way < count; way++) {
				int found = FindWay(way, count, targets, from, done);
				from = targets[found];
				done[found] = 1;
			}
			done[0] = 0;
			{
				int target = FUN_0040dfe0(mcRacePoint::GetCount() - 1);
				FindWay(way, 1, &target, from, done);
			}
		} else {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
			int from = 0;
			int checkpoint;
			for (checkpoint = 0; checkpoint < mcRacePoint::GetCount(); checkpoint++) {
				for (int index = 0; index < NumPoints; index++) {
					if (Points[index].Checkpoint == checkpoint) {
						if (checkpoint)
							FindWay(checkpoint - 1, 1, &index, from, done);
						from = index;
						break;
					}
				}
			}
			if (NumLaps > 1) {
				for (int index = 0; index < NumPoints; index++) {
					if (Points[index].Checkpoint == 0) {
						if (checkpoint)
							FindWay(checkpoint - 1, 1, &index, from, done);
						break;
					}
				}
			}
		}
	}
}

// Same instructions for the most part. Retail has graph in edi, ours keeps it on the stack; the places of i, numWays and k on the stack
// differ, and retail loads Points before it calls FindPoint.
// Tried: no reference or one that is not const, pointer arithmetic for the point, i in the for, graph declared at the top.
// 0x00412B70
aiPathGraph *mcRaceEditor::FUN_00412b70(int &count)
{
	unsigned short i = 0;
	if (!NumOpponents)
		return 0;
	int roads[1028];
	int shortcuts[1028];
	memset(shortcuts, -1, sizeof(shortcuts));
	if (!Ways)
		FindWays();
	int numWays = NumLaps > 1 ? mcRacePoint::GetCount() : mcRacePoint::GetCount() - 1;
	for (; i < numWays; i++) {
		// A way begins where the one before it ends.
		for (unsigned short j = i != 0; j < Ways[i].NumSteps; j++) {
			int node = Ways[i].Steps[j].Node;
			if (node < RAILNETWORK->NumRoads) {
				if (RAILNETWORK->GetRoad(node)->Type == aiRoad::TYPE_INTERSECTION) {
					roads[count] = node;
					count++;
				}
			} else {
				shortcuts[count - 1] = node - RAILNETWORK->NumRoads;
			}
		}
	}
#line 4821
	aiPathGraph *graph = NEW aiPathGraph(count + 2);
	graph->Clear(count);
	aiPathPoint point;
	for (unsigned short k = 0; k < count; k++) {
		const mcRacePoint &racePoint = Points[FindPoint(RAILNETWORK->GetRoad(roads[k])->Center)];
		point.Unknown02 = racePoint.Checkpoint >= 0;
		point.Road = roads[k];
		point.Speed = -1.0f;
		point.Unknown08 = -1.0f;
		if (k != count - 1) {
			point.NumEdges = 1;
			point.Edges[0].Probability = 1.0f;
			int shortcut = shortcuts[k];
			point.Edges[0].Shortcut = shortcut;
			if (shortcut <= -1)
				point.Edges[0].Shortcut = 0xffff;
			point.Edges[0].Point = k + 1;
		} else if (NumLaps > 1) {
			point.NumEdges = 1;
			point.Edges[0].Probability = 1.0f;
			int shortcut = shortcuts[k];
			point.Edges[0].Shortcut = shortcut;
			if (shortcut <= -1)
				point.Edges[0].Shortcut = 0xffff;
			point.Edges[0].Point = 0;
		}
		graph->SetPoint(k, point);
	}
	return graph;
}

// Same instructions. Retail has the number of the line and selected in ebp and 0 and text in ebx, here it is the other way around; maxWidth, x
// and font have other places on the stack.
// Tried: GetText(), text and string or i declared at the top, textY inside the loop, maxWidth before left.
// 0x0040CF50
void mcRaceEditor::DrawDialog()
{
	txtFontTex *font = Font;
	txtFormat format;
	if (State == STATE_DIALOG)
		DialogAlpha = DialogAlpha < 251 ? DialogAlpha + 5 : DialogAlpha;
	else
		DialogAlpha = DialogAlpha > 6 ? DialogAlpha - 6 : DialogAlpha;
	if (DialogAlpha < 5)
		return;

	int y = MenuTop;
	int top = MenuTop - 10;
	unsigned int selected = DialogAlpha << 24 | 0xffffff;
	int left = 0;
	int maxWidth = 0;
	int boxHeight;
	int width, height;
	float textY;
	if (Dialog == DIALOG_EXIT) {
		for (int i = 0; i < 3; i++) {
			format.SetBox(0, 1000, 100, Width - 100);
			format.SetAlign(txtFormat::CENTER);
			format.Flags |= txtFormat::WORD_WRAP;
			format.SetPosition(0, 0);
			txtStringData *string;
			if (i == 0)
				string = STRINGTABLE.Get("AreYouSure");
			else if (i == 1)
				string = STRINGTABLE.Get("Yes");
			else
				string = STRINGTABLE.Get("No");
			const wchar_t *text = string->Text;
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			int x = Width / 2 - width / 2;
			font->Draw(0.0f, textY, text, 1.0f, 1.0f, &format, false, 0);
			if (i == 1) {
				Rects[14].Position.Set((float)x, textY);
				Rects[14].Size.Set((float)width, (float)height);
			} else if (i == 2) {
				Rects[15].Position.Set((float)x, textY);
				Rects[15].Size.Set((float)width, (float)height);
			}
			y += height;
			if (width > maxWidth) {
				maxWidth = width + 20;
				left = x - 10;
			}
			boxHeight = y - top + 10;
		}
	} else if (Dialog == DIALOG_RENAME) {
		for (int i = 1; i <= 2; i++) {
			format.SetBox(0, 1000, 0, Width);
			format.SetPosition(0, 0);
			txtStringData *string;
			if (i == 1)
				string = STRINGTABLE.Get("RE_CHANGE_RACENAME");
			else
				string = STRINGTABLE.Get("RE_KEEP_DEFAULT_NAME");
			const wchar_t *text = string->Text;
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			int x = Width / 2 - width / 2;
			float textX = (float)x;
			font->Draw(textX, textY, text, 1.0f, 1.0f, &format, false, 0);
			if (i == 1) {
				Rects[12].Position.Set(textX, textY);
				Rects[12].Size.Set((float)width, (float)height);
			} else {
				Rects[13].Position.Set(textX, textY);
				Rects[13].Size.Set((float)width, (float)height);
			}
			y += height;
			if (width + 20 > maxWidth) {
				maxWidth = width + 36;
				left = x - 18;
			}
			boxHeight = y - top + 10;
		}
	} else {
		const wchar_t *text = Message;
		if (text) {
			format.SetBox(0, 200, 0, 200);
			format.SetAlign(txtFormat::CENTER);
			format.Flags |= txtFormat::WORD_WRAP;
			format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			int x = Width / 2 - 100;
			font->Draw((float)x, (float)y, text, 1.0f, 1.0f, &format, false, 0);
			boxHeight = height + 20;
			gfxRenderState::SetTexture(BorderTexture);
			gfxDrawRect(x - 18, top, x - 18 + 236, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
		}
		return;
	}
	gfxRenderState::SetTexture(BorderTexture);
	gfxDrawRect(left, top, left + maxWidth, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
}

// Same steps. Retail expands UNICODE_COPY for the last "--" as well, so the registers after it differ, and it loads Points into a register
// before the addition for point. Tried: Text or GetText(), a const point, the text of the last "--" in a variable of its own or none.
// Our name. The name of the race and what the current point is, below the enlarged part of the map.
// 0x00410250
void mcRaceEditor::DrawInfo()
{
	USES_UNICODE;
	txtFormat format;
	unsigned int color = PackColor((int)(CommandColor.x * 255.0f), (int)(CommandColor.y * 255.0f), (int)(CommandColor.z * 255.0f), PointAlpha);
	unsigned int titleColor = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), PointAlpha);
	int width = 0;
	int height;
	txtFontTex *font = SmallFont;
	format.Color = titleColor;
	mcRacePoint &point = Points[CurrentPoint];
	int border = Width - ZoomLeft - ZoomSize;
	format.SetPosition(0, 0);
	format.Flags = txtFormat::CENTER | txtFormat::WORD_WRAP;
	format.Left = ZoomLeft - border;
	format.Right = Width;
	const wchar_t *text = STRINGTABLE.Get("RE_RaceName")->GetText();
	int y = ZoomTop + ZoomSize + 25;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 17;
	format.Flags = 0;
	format.Color = color;
	format.Left = 0;
	format.SetPosition(0, 0);
	char buffer[256];
	formatf(buffer, sizeof(buffer), "%s", EditorRace.Name);
	text = UNICODE_COPY(buffer);
	font->Measure(width, height, text, 1.0f, 1.0f, &format);
	if (width > ZoomSize) {
		int length = strlen(EditorRace.Name);
		do {
			format.SetPosition(0, 0);
			formatf(buffer, sizeof(buffer), "%s", EditorRace.Name);
			buffer[length] = 0;
			strcat(buffer, "...");
			text = UNICODE_COPY(buffer);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			length--;
		} while (width > ZoomSize);
	}
	format.SetPosition(0, 0);
	format.SetAlign(txtFormat::CENTER);
	format.Flags |= txtFormat::WORD_WRAP;
	format.Left = ZoomLeft - border;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("HS_short_Checkpoint")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Color = color;
	y += 17;
	format.SetPosition(0, 0);
	if (point.Checkpoint == 0) {
		text = STRINGTABLE.Get("RE_StartLine")->GetText();
	} else if (point.Checkpoint == mcRacePoint::GetCount() - 1 && mcRacePoint::GetCount() > 0) {
		text = STRINGTABLE.Get("RE_FinishLine")->GetText();
	} else if (point.Checkpoint > 0) {
		formatf(buffer, sizeof(buffer), "%d", point.Checkpoint);
		text = UNICODE_COPY(buffer);
	} else {
		formatf(buffer, sizeof(buffer), "--");
		text = UNICODE_COPY(buffer);
	}
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 17;
	format.SetPosition(0, 0);
	if (RaceType != 7 && RaceType != 4 && point.Checkpoint >= 0) {
		formatf(buffer, sizeof(buffer), "%d", point.Time);
		const wchar_t *seconds = UNICODE_COPY(buffer);
		const wchar_t *timeFormat = UNICODE_COPY("%s %s");
		wchar_t time[40];
		swprintf(time, timeFormat, STRINGTABLE.Get("RE_TimeColon")->GetText(), seconds);
		font->Draw(0.0f, (float)y, time, 1.0f, 1.0f, &format, false, 0);
	} else {
		formatf(buffer, sizeof(buffer), "--");
		text = UNICODE_COPY(buffer);
		font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	}
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("RE_Ai")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Color = color;
	y += 17;
	format.SetPosition(0, 0);
	if (HasPlacedPoint())
		text = STRINGTABLE.Get("RE_Disabled")->GetText();
	else
		text = STRINGTABLE.Get("RE_Enabled")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
}

// Same length of code, only registers: retail has graph in ebp, this in edi and the index of the first loop in ebx, we have ebx, ebp and edi. Retail sets graph to 0 together with count, before the test of NumOpponents, and keeps count in ebx in the loop of the waypoints (numWaypoints = count). Both written so give the stream a register (ebx) and a frame of 0x380 instead of 0x378 bytes; retail has the stream only on the stack. Tried: order and place of the declarations, one or two streams, nested ifs, points with and without locals.
// Our name. Writes the race as the races of the game are written: one file with the course, the opponents and their way, one with the setting.
// The path is one of the network of the developers.
// 0x00412DD0
void mcRaceEditor::WriteRaceFiles()
{
	if (mcRacePoint::GetCount() <= 1)
		return;
	char text[256];
	formatf(text, sizeof(text), "T:/mc2/assets/tune/race/%s/myRaceFile", CityNames[EditorCity]);
	Stream *stream = ASSETP->Create(text, "rac", false);
	if (!stream)
		return;
	datTokenizer tokenizer("myRace", stream);
	int count = 0;
	aiPathGraph *graph;
	Vector2 direction;
	if (NumOpponents > 0) {
		graph = FUN_00412b70(count);
		const aiPathPoint *points = graph->Points;
		aiRoad *first = RAILNETWORK->GetRoad(points[0].Road);
		aiRoad *second = RAILNETWORK->GetRoad(points[1].Road);
		direction.Set(second->Center);
		direction.Subtract(first->Center);
		direction.Normalize();
		direction.Scale(10.0f);
	} else {
		graph = 0;
		direction.Set(0.0f, 0.0f);
	}

	tokenizer.Put("RaceType ", 0);
	tokenizer.Put(RaceTypeNames[RaceType], 0);
	tokenizer.Put("\n", 0);
	tokenizer.Put("RaceStartTime 0.000000\n", 0);
	tokenizer.Put("NumOfLaps ", 0);
	tokenizer.Put(NumLaps);
	tokenizer.Put("\n", 0);
	tokenizer.Put("RaceDensity ", 0);
	formatf(text, sizeof(text), "%d\t%d\n", AmbientDensity, PedestrianDensity);
	tokenizer.Put(text, 0);
	tokenizer.Put("RacePreAudio 0 0 0 0 0 0\n", 0);
	tokenizer.Put("CountDownLength 3.000000\n", 0);
	tokenizer.Put("NumShortcut ", 0);
	tokenizer.Put(Race->NumPathFindingShortcuts);
	for (int i = 0; i < Race->NumPathFindingShortcuts; i++) {
		tokenizer.Put("\nShortcut\n{", 0);
		tokenizer.Put("\n\tSourceIntersection ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->SourceIntersection);
		tokenizer.Put("\n\tDestinationIntersection ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->DestinationIntersection);
		tokenizer.Put("\n\tnumShortcutNodes ", 0);
		tokenizer.Put(Race->GetPathFindingShortcut(i)->NumPoints);
		for (int j = 0; j < Race->GetPathFindingShortcut(i)->NumPoints; j++) {
			const aiShortcutPoint &point = Race->GetPathFindingShortcut(i)->Points[j];
			char line[256];
			formatf(line, sizeof(line), "\n\t%.6f 0.000000 %.6f %.6f 0 -1.00000", point.Position.x, point.Position.y, point.Radius);
			tokenizer.Put(line, 0);
		}
		tokenizer.Put("\n}\n\n", 0);
	}

	tokenizer.Put("PlayerPosDir ", 0);
	const Vector3 &start = Points[FUN_0040dfe0(0)].Position;
	Vector2 position;
	position.Set(start.x, start.z);
	formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\t", position.x, position.y);
	tokenizer.Put(text, 0);
	formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\n", direction.x, direction.y);
	tokenizer.Put(text, 0);
	tokenizer.Put("numCheckpoints ", 0);
	formatf(text, sizeof(text), "%d", mcRacePoint::GetCount());
	tokenizer.Put(text, 0);
	tokenizer.Put("\n\n", 0);
	for (int k = 0; k < mcRacePoint::GetCount(); k++) {
		const mcRacePoint &point = Points[FUN_0040dfe0(k)];
		tokenizer.Put("Checkpoint ", 0);
		Vector3 checkpoint;
		checkpoint.Set(point.Position);
		float unknown2C, radius;
		if (point.Placed) {
			unknown2C = 8.0f;
			radius = 10.0f;
		} else {
			radius = RAILNETWORK->GetRoad(point.Intersection)->LeftRadius;
			unknown2C = radius * 1.3f;
		}
		tokenizer.Put(checkpoint);
		tokenizer.Put(" ", 0);
		tokenizer.Put(unknown2C);
		tokenizer.Put(" ", 0);
		tokenizer.Put(radius);
		tokenizer.Put(" ", 0);
		tokenizer.Put(300.0f);
		tokenizer.Put(" ", 0);
		tokenizer.Put(point.Time);
		tokenizer.Put("\n", 0);
	}

	// Beside each other. The opponents start next to the player.
	Vector2 side(direction.y, direction.x);
	tokenizer.Put("numOpponents ", 0);
	formatf(text, sizeof(text), "%d\n\n", NumOpponents);
	tokenizer.Put(text, 0);
	for (int opponent = 0; opponent < NumOpponents; opponent++) {
		position.x += side.x;
		position.y += side.y;
		tokenizer.Put("Opponent\n{\n", 0);
		tokenizer.Put("\tCarType ", 0);
		formatf(text, sizeof(text), "%s\n", CarNames[OpponentCars[opponent]]);
		tokenizer.Put(text, 0);
		tokenizer.Put("\tPosDir ", 0);
		formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\t", position.x, position.y);
		tokenizer.Put(text, 0);
		formatf(text, sizeof(text), "%.5f\t0.0000\t%.5f\n", direction.x, direction.y);
		tokenizer.Put(text, 0);
		tokenizer.Put("\tDisabledAtStart 0\n", 0);
		tokenizer.Put("\tRemoveAtEnd 0\n", 0);
		tokenizer.Put("\tRespawnCop 0\n", 0);
		tokenizer.Put("\tCopBehaveRam 1\n", 0);
		tokenizer.Put("\tCopBehaveNudge 1\n", 0);
		tokenizer.Put("\tCopBehaveBlock 1\n", 0);
		tokenizer.Put("\tCopBehaveAlongside 1\n", 0);
		tokenizer.Put("\tAttackPlayersOnly 0\n", 0);
		mcProgress &progress = PROGRESSMGR->Progress;
		bool slipstream = progress.IsSlipstreamUnlocked(true);
		bool burnout = progress.IsBurnoutUnlocked(true);
		int numPersonality = 0;
		if (slipstream)
			numPersonality++;
		if (burnout)
			numPersonality++;
		if (numPersonality) {
			tokenizer.Put("\tnumPersonality ", 0);
			tokenizer.Put(numPersonality);
			tokenizer.Put("\n", 0);
			tokenizer.Put("\tPersonality\n", 0);
			tokenizer.Put("\t{\n", 0);
			if (slipstream)
				tokenizer.Put("\t\tUseSST -5\n", 0);
			if (burnout)
				tokenizer.Put("\t\tUseBurnoutStart -1\n", 0);
			tokenizer.Put("\t}\n", 0);
		}
		tokenizer.Put("\tRoute\n", 0);
		tokenizer.Put("\t{\n", 0);
		tokenizer.Put("\t\tRedoStartCutOnLap 0\n", 0);
		tokenizer.Put("\t\tNumOfLaps ", 0);
		tokenizer.Put(NumLaps);
		tokenizer.Put("\n", 0);
		if (graph) {
			tokenizer.Put("\t\tnumWaypoints ", 0);
			tokenizer.Put(count);
			tokenizer.Put("\n", 0);
			for (int j = 0; j < count; j++) {
				tokenizer.Put("\t\tWaypoint ", 0);
				const aiPathPoint &point = graph->Points[j];
				tokenizer.Put(point.Road);
				tokenizer.Put(point.Unknown02);
				tokenizer.Put(point.Speed);
				tokenizer.Put(-1.0f);
				tokenizer.Put("\n", 0);
			}
			int numEdges = count - 1;
			tokenizer.Put("\n", 0);
			tokenizer.Put("\t\tnumEdges ", 0);
			tokenizer.Put(numEdges);
			tokenizer.Put("\n", 0);
			for (int edge = 0; edge < numEdges; edge++) {
				tokenizer.Put("\t\tedge ", 0);
				const aiPathPoint &point = graph->Points[edge];
				tokenizer.Put(edge);
				tokenizer.Put(point.Edges[0].Point);
				tokenizer.Put(point.Edges[0].Probability);
				unsigned short shortcut = point.Edges[0].Shortcut;
				tokenizer.Put(shortcut < 65000 ? shortcut : -1);
				tokenizer.Put("\n", 0);
			}
		}
		tokenizer.Put("\t}\n", 0);
		tokenizer.Put("}\n", 0);
	}
	tokenizer.Put("NumTriggers 0\n", 0);
	stream->Close();
	delete graph;

	formatf(text, sizeof(text), "T:/mc2/assets/tune/race/%s/myRaceFile", CityNames[EditorCity]);
	Stream *infoStream = ASSETP->Create(text, "rinf", false);
	if (!infoStream)
		return;
	datTokenizer info("myRace", infoStream);
	info.Put("City ", 0);
	info.Put(CityNames[EditorCity], 0);
	info.Put("\n", 0);
	info.Put("Time ", 0);
	info.Put(TimeOfDayNames[TimeOfDay], 0);
	info.Put("\n", 0);
	info.Put("Weather ", 0);
	info.Put(WeatherNames[Weather], 0);
	info.Put("\n", 0);
	info.Put("RaceType ", 0);
	info.Put(RaceTypeNames[RaceType], 0);
	info.Put("\n", 0);
	infoStream->Close();
}

// Same instructions but for about 40 places, frame 0xf4 bytes instead of 0xf8. What differs:
// 1. Retail stores the first copy of Cursor (ebp+0x68) before the call of SetTexture and reads it from there after it, we keep it in edi and ebx;
//    the second copy goes through two registers more. The other registers up to the end of the first loop follow from this.
// 2. Retail multiplies iconScale and iconWidth again for textScale, we keep the product; it multiplies with 1.4 first, we with textScale.
// 3. The two branches that set WayTime to 0 are not shared in retail.
// Tried: Vector2 with = and with an initialization, one or two of them for the whole function, one variable for iconScale and textScale.
// Our name. Draws the map again, larger around the cursor, then on both the places without a checkpoint, the cursor, the checkpoints and
// a dot that runs along the way of the opponents.
// 0x00410900
void mcRaceEditor::DrawPoints()
{
	USES_UNICODE;
	txtFormat format;
	if (State == STATE_MENU && Page == 2 || State == STATE_MENU && Page == 3 || State == STATE_MAP)
		PointAlpha = PointAlpha < 251 ? PointAlpha + 5 : PointAlpha;
	else
		PointAlpha = PointAlpha > 4 ? PointAlpha - 5 : PointAlpha;
	unsigned int mapColor = PackColor(255, 255, 255, PointAlpha);
	int alpha = Min(PointAlpha, (int)(CheckpointColor.w * 255.0f));
	if (State == STATE_MAP)
		CursorAlpha = CursorAlpha < 251 ? CursorAlpha + 5 : CursorAlpha;
	else
		CursorAlpha = CursorAlpha > 4 ? CursorAlpha - 5 : CursorAlpha;
	unsigned int cursorColor = PackColor(255, 255, 255, CursorAlpha);

	Vector2 position;
	position = Cursor;
	gfxRenderState::SetTexture(MapTexture);
	Vector2 zoom;
	zoom = position;
	zoom.Subtract(MapOffset);
	zoom.Scale(512.0f / MapSize);
	float size = ZoomSize / Zoom;
	float bottom = MapTexture->Height - zoom.y;
	zoom.x -= size * 0.5f;
	zoom.y -= size * 0.5f;
	bottom -= size * 0.5f;
	if (zoom.x < 0.0f)
		zoom.x = 0.0f;
	if (bottom < 0.0f)
		bottom = 0.0f;
	gfxDrawRect(ZoomLeft, ZoomTop, ZoomLeft + ZoomSize + 4, ZoomTop + ZoomSize + 4, (int)zoom.x, (int)(bottom + size), (int)(zoom.x + size),
		(int)bottom, mapColor, 0, 0, 0.0f);

	for (int i = 0; i < NumPoints; i++) {
		mcRacePoint &point = Points[i];
		if (point.Placed && NumOpponents > 0 || point.Checkpoint >= 0)
			continue;
		gfxRenderState::SetTexture(DotTexture);
		int width = DotTexture->Width;
		int height = DotTexture->Height;
		int x = (int)point.ScreenPosition.x - width / 2;
		int y = (int)point.ScreenPosition.y - height / 2;
		unsigned int color;
		if (i == CurrentPoint) {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(255, 252, 0, PointAlpha * 3 / 4);
			if (ShowPointIds) {
				char text[25];
				formatf(text, sizeof(text), "Id: %d", point.Intersection);
				FUN_005f9e70(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.Intersection)->LeftRadius);
					FUN_005f9e70(100, 30, text, -1);
				}
			}
		} else if (point.Placed) {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(145, 225, 165, PointAlpha * 3 / 4);
		} else {
			if (point.DifferentHeight)
				gfxDrawRect(x - 4, y - 4, x + width + 4, y + height + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			color = PackColor(140, 162, 220, PointAlpha * 3 / 4);
		}
		gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, color, 0, 0, 0.0f);

		gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
		Vector2 position;
		position = point.ScreenPosition;
		position.Subtract(MapOffset);
		position.Scale(512.0f / MapSize);
		position.Subtract(zoom);
		if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
			int half = (int)(width * (Zoom * 0.333333f + 1.0f)) / 2;
			int x = (int)(position.x * Zoom) + ZoomLeft;
			int y = (int)(position.y * Zoom) + ZoomTop;
			if (point.DifferentHeight)
				gfxDrawRect(x - half - 4, y - half - 4, x + half + 4, y + half + 4, 0, height, width, 0, PackColor(155, 155, 155, PointAlpha * 3 / 4), 0, 0, 0.0f);
			gfxDrawRect(x - half, y - half, x + half, y + half, 0, height, width, 0, color, 0, 0, 0.0f);
		}
		gfxRenderState::SetScissorRect(0, 0, Width, Height);
	}

	Vector2 cursor;
	cursor = Cursor;
	gfxRenderState::SetTexture(SelectTexture);
	int width = SelectTexture->Width;
	int height = SelectTexture->Height;
	int x = (int)cursor.x - width / 2;
	int y = (int)cursor.y - height / 2;
	gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, cursorColor, 0, 0, 0.0f);
	gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
	cursor = Cursor;
	position = cursor;
	position.Subtract(MapOffset);
	position.Scale(512.0f / MapSize);
	position.Subtract(zoom);
	if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
		int half = (int)(SelectIconScale * 100.0f) * width / 100;
		int x = (int)(position.x * Zoom) + ZoomLeft;
		int y = (int)(position.y * Zoom) + ZoomTop;
		gfxDrawRect(x - half, y - half, x + half, y + half, 0, height, width, 0, cursorColor, 0, 0, 0.0f);
	}
	gfxRenderState::SetScissorRect(0, 0, Width, Height);

	for (int j = 0; j < mcRacePoint::GetCount(); j++) {
		txtFontTex *font = SmallFont;
		mcRacePoint &point = Points[Checkpoints[j]];
		gfxRenderState::SetTexture(CheckpointTexture);
		unsigned int color;
		wchar_t text[10];
		if (point.Checkpoint == 0) {
			if (NumLaps > 1) {
				color = PackColor(226, 221, 40, alpha);
				swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("L"));
			} else {
				color = PackColor(50, 250, 3, alpha);
				swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("S"));
			}
		} else if (NumLaps == 1 && point.Checkpoint == mcRacePoint::GetCount() - 1 && mcRacePoint::GetCount() > 0) {
			color = PackColor(220, 0, 133, alpha);
			swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY("F"));
		} else {
			color = PackColor((int)(CheckpointColor.x * 255.0f), (int)(CheckpointColor.y * 255.0f), (int)(CheckpointColor.z * 255.0f), alpha);
			char number[25];
			formatf(number, sizeof(number), "%d", point.Checkpoint);
			swprintf(text, UNICODE_COPY("%s"), UNICODE_COPY(number));
		}
		if (point.Selected) {
			format.Color = PackColor(255, 252, 0, alpha);
			if (ShowPointIds) {
				char text[25];
				formatf(text, sizeof(text), "Id: %d", point.Intersection);
				FUN_005f9e70(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.Intersection)->LeftRadius);
					FUN_005f9e70(100, 30, text, -1);
				}
			}
		} else {
			format.Color = PackColor(0, 0, 0, alpha);
		}

		float scale = point.Scale;
		int width = CheckpointTexture->Width;
		int height = CheckpointTexture->Height;
		int drawWidth = width;
		int drawHeight = height;
		if (scale >= 1.0f) {
			drawWidth = (int)(width * scale);
			drawHeight = (int)(height * scale);
		}
		int x = (int)point.ScreenPosition.x - drawWidth / 2;
		int y = (int)point.ScreenPosition.y - drawHeight / 2;
		gfxDrawRect(x, y, x + drawWidth, y + drawHeight, 0, height, width, 0, color, 0, 0, 0.0f);

		gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
		position = point.ScreenPosition;
		position.Subtract(MapOffset);
		position.Scale(512.0f / MapSize);
		position.Subtract(zoom);
		if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
			float iconScale = Zoom * 0.333333f + 1.0f;
			float iconWidth = (float)width;
			int half = (int)(iconScale * iconWidth) / 2;
			int x = (int)(position.x * Zoom) + ZoomLeft;
			int y = (int)(position.y * Zoom) + ZoomTop;
			gfxDrawRect(x - half, y - half, x + half, y + half, 0, height, width, 0, color, 0, 0, 0.0f);
			format.SetPosition(0, 0);
			int textWidth, textHeight;
			font->Measure(textWidth, textHeight, text, 1.0f, 1.0f, &format);
			float textScale = (iconScale * iconWidth - 4.0f) / textHeight;
			font->Measure(textWidth, textHeight, text, textScale, textScale, &format);
			if (textWidth >= half) {
				textScale = half * 1.4f * textScale / textWidth;
				font->Measure(textWidth, textHeight, text, textScale, textScale, &format);
			}
			font->Draw(x - textWidth / 2, y - textHeight / 2, text, textScale, textScale, &format, false, 0);
		}
		gfxRenderState::SetScissorRect(0, 0, Width, Height);

		format.SetPosition(0, 0);
		if (point.Selected)
			format.Color = PackColor(255, 252, 0, PointAlpha);
		else
			format.Color = PackColor(0, 0, 0, PointAlpha);
		if (point.Checkpoint >= 10 && (point.Checkpoint != mcRacePoint::GetCount() - 1 || NumLaps != 1))
			font->Draw(x + 1, y + 2, text, scale, scale, &format, false, 0);
		else
			font->Draw(x + 4, y + 2, text, scale, scale, &format, false, 0);
		if (scale > 0.7f)
			point.Scale = scale - 0.07f;
	}

	if (ShowWays && mcRacePoint::GetCount() > 1 && NumOpponents > 0) {
		if (NumLaps > 1 && WayTime >= mcRacePoint::GetCount() * 60)
			WayTime = 0;
		else if (NumLaps <= 1 && WayTime >= (mcRacePoint::GetCount() - 1) * 60)
			WayTime = 0;
		mcRaceWay &way = Ways[WayTime / 60];
		for (int k = 0; k < way.NumSteps; k++) {
			gfxRenderState::SetTexture(DotTexture);
			int width = DotTexture->Width;
			int height = DotTexture->Height;
			int node = way.Steps[k].Node;
			if (node < RAILNETWORK->NumRoads) {
				const Vector2 &road = RAILNETWORK->GetRoad(node)->Center;
				position = road;
				int index = FindPoint(position);
				if (index >= 0) {
					const Vector2 &screen = Points[index].ScreenPosition;
					int x = (int)screen.x - width / 2;
					int y = (int)screen.y - height / 2;
					gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, PackColor(255, 253, 0, alpha), 0, 0, 0.0f);
				} else {
					DrawIcon(position, width, height);
				}
			} else {
				aiShortcut *shortcut = Race->GetPathFindingShortcut(node - RAILNETWORK->NumRoads);
				for (int l = 0; l < shortcut->NumPoints; l++)
					DrawIcon(shortcut->Points[l].Position, width, height);
			}
		}
		WayTime++;
	}

	gfxRenderState::SetTexture(BorderTexture);
	gfxDrawRect(ZoomLeft - 6, ZoomTop - 6, ZoomLeft + ZoomSize + 10, ZoomTop + ZoomSize + 10, 0, 128, 128, 0, mapColor, 0, 0, 0.0f);
}

// Only registers and slots in 67 lines of 2,100: in the loop for OpponentCars retail has option in edi and at ebp-0x10, and this at ebp-0x14;
// we have option only at ebp-0x14 and this at ebp-0x10, and in the branch for the first car retail keeps the text of the car on the stack. For
// "tune/ui/%dx%d" retail loads Height into ecx and Width into eax, we use eax and ecx. Tried: GetText() and Text, the text of the car and the
// format as locals or not, the order and the scope of option, text and name.
// Our name.
// 0x00415FB0
void mcRaceEditor::CreateMenu()
{
	USES_UNICODE;
	HasMenu = true;
#line 720
	Menu = NEW mcRaceEditorMenu;
	mcRaceEditorMenu *menu = Menu;
#line 722
	Base = NEW uiBase("reBase");
	Base->SetLanguage("", LanguageID, 0, true);
	uiInput::SetDefaultDevices(uiInput::Keyboard | uiInput::PadAll);
	uiInput::SetDefaultScanCode(uiInput::Cancel, 1);
#line 728
	menu->Mouse = NEW mcUiMouse;
#line 732
	menu->Background = NEW mcUiBackground("EditorBack", 10);
	SetWindow();
	menu->Background->SetWindow(WindowX, WindowY, WindowWidth, WindowHeight);
	char directory[100];
	formatf(directory, sizeof(directory), "tune/ui/%dx%d", Width, Height);
	Base->SetDirectory(directory);

#line 752
	menu->MapInput = NEW uiInput("mapInput", 0);
	menu->MapInput->SetActive(true);

#line 762
	menu->Keyboard = NEW mcUiKeyboard("reKeyboard", 0);
	menu->Keyboard->Hide(false);
	menu->Keyboard->Create(9, 10, sizeof(EditorRace.Name), EditorRace.Name,
		mcUiKeyboard::KEYS_DIGITS | mcUiKeyboard::KEYS_LETTERS | mcUiKeyboard::KEYS_8 | mcUiKeyboard::KEYS_10 | mcUiKeyboard::KEYS_20);
#line 766
	menu->KeyboardInput = NEW uiInput("reKeyboardInput", 0);
	menu->KeyboardInput->SetActive(false);
	menu->KeyboardInput->AddReceiver(menu->Keyboard, uiInputAny, &uiWidget::ReceiveEvent);

#line 781
	menu->AsyncIo = NEW mcUiAsyncIo;
#line 782
	menu->Smoke = NEW mcUiSmoke("reSMOKE", 40);

#line 784
	menu->FlowControl = NEW mcUiFlowControl;
#line 785
	menu->TextMenu = NEW mcUiCentralMenu("reTextMenu", 10);
	menu->TextMenu->SetFlowControl(menu->FlowControl);
#line 787
	menu->Navigator = NEW mcUiNavigator("reNavigator", menu->FlowControl, menu->TextMenu);
#line 788
	menu->Perimeter = NEW mcUiPerimeter("rePerimeter", 20);
#line 790
	menu->Input = NEW uiInput("reInput", 0);
	menu->Input->SetActive(false);
	menu->Input->AddReceiver(menu->Navigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->Navigator->SetInput(menu->Input);

#line 800
	menu->CarFlowControl = NEW mcUiFlowControl;
#line 801
	menu->CarMenu = NEW mcUiCentralMenu("reCarMenu", 10);
	menu->CarMenu->SetFlowControl(menu->CarFlowControl);
#line 803
	menu->CarNavigator = NEW mcUiNavigator("reCarNavigator", menu->CarFlowControl, menu->CarMenu);
#line 804
	menu->CarHeading = NEW mcUiHeading("reCarMenuHeading", "CM_vehicles_single_player_Help", 10);
#line 806
	menu->CarInput = NEW uiInput("reCarInput", 0);
	menu->CarInput->SetActive(false);
	menu->CarInput->AddReceiver(menu->CarNavigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->CarNavigator->SetInput(menu->CarInput);

#line 815
	menu->CarVehicles = NEW mcUiVehicle3d("reCarVehicles", 20);
	menu->CarVehicles->SetFlowControl(menu->CarFlowControl);
	menu->CarVehicles->SmokeName = "reSMOKE";
	menu->CarNavigator->SetVehicles(menu->CarVehicles);

#line 821
	menu->RaceFlowControl = NEW mcUiFlowControl;
#line 822
	menu->RaceMenu = NEW mcUiCentralMenu("reRaceMenu", 10);
	menu->RaceMenu->SetFlowControl(menu->RaceFlowControl);
#line 824
	menu->RaceNavigator = NEW mcUiNavigator("reRaceNavigator", menu->RaceFlowControl, menu->RaceMenu);
#line 826
	menu->RaceInput = NEW uiInput("reRaceInput", 0);
	menu->RaceInput->SetActive(false);
	menu->RaceInput->AddReceiver(menu->RaceNavigator, uiInputAny, &uiWidget::ReceiveEvent);
	menu->RaceNavigator->SetInput(menu->RaceInput);

#line 835
	menu->AmbientDensity = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_None", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_Low", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_Medium", 0, -1, 0, -1, true);
	menu->AmbientDensity->AddOption("RO_Traffic_Density_High", 0, -1, 0, -1, true);
	menu->AmbientDensity->Select(AmbientDensity);

#line 842
	menu->PedestrianDensity = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->PedestrianDensity->SetNext(menu->AmbientDensity);
	menu->PedestrianDensity->AddOption("RO_Pedestrian_Density_None", 0, 0, 0, -1, true);
	menu->PedestrianDensity->AddOption("RO_Pedestrian_Density_On", 0, 3, 0, -1, true);
	menu->PedestrianDensity->SelectValue(PedestrianDensity);

	mcProgress &progress = PROGRESSMGR->Progress;
	char name[80];
	for (int i = 0; i < 2; i++) {
#line 853
		menu->OpponentCars[i] = NEW mcUiFlowControl::SelectionGroup(300, -1);
		for (int j = 0; j < 32; j++) {
			datRef<mcUiFlowControl::SelectionOption> option;
			wchar_t text[80];
			formatf(name, sizeof(name), "CM_%s", CarNames[j]);
			if (i == 0) {
				const wchar_t *format = UNICODE_COPY("%s %s");
				swprintf(text, format, STRINGTABLE.Get("RE_Vehicle_Select_A")->GetText(), STRINGTABLE.Get(name)->GetText());
			} else {
				const wchar_t *format = UNICODE_COPY("%s %s");
				swprintf(text, format, STRINGTABLE.Get("RE_Vehicle_Select_B")->GetText(), STRINGTABLE.Get(name)->GetText());
			}
			option = menu->OpponentCars[i]->AddOption(text, 0, -1, 0, -1, 0).Option;
			option->SetValue(j);
			option->Disabled = !progress.IsCarUnlocked(j);
			option->FUN_004b28c0(j);
		}
		menu->OpponentCars[i]->Select(OpponentCars[i]);
		if (i == 1)
			menu->OpponentCars[1]->SetNext(menu->OpponentCars[0]);
	}

#line 879
	menu->PlayerOnly = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->PlayerOnly->AddOption("RE_PlayerOnlyMessage", 0, 0, 0, -1, true);

#line 882
	menu->NumOpponents = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->NumOpponents->SetNext(menu->OpponentCars[0]);
	menu->NumOpponents->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetCarsGroup, this);
	menu->NumOpponents->AddOption("RO_AIPlayers_0", 0, 0, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_1", 0, 1, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_2", 0, 2, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_3", 0, 3, 0, -1, true);
	menu->NumOpponents->AddOption("RO_AIPlayers_4", 0, 4, 0, -1, true);
	menu->NumOpponents->SelectValue(NumOpponents == mcEditorRaces::NOT_SET ? 4 : NumOpponents);

#line 894
	menu->Timer = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->Timer->SetNext(menu->PedestrianDensity);
	menu->Timer->AddOption("CM_time_global", 0, 2, 0, -1, true);
	menu->Timer->AddOption("CM_time_local", 0, 1, 0, -1, true);
	menu->Timer->AddOption("CM_no_time", 0, 0, 0, -1, true);
	menu->Timer->SelectValue(Timer);

#line 901
	menu->NumLaps = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->NumLaps->SetNext(menu->Timer);
	menu->NumLaps->AddOption("RE_ONE_LAP", 0, 1, 0, -1, true);
	menu->NumLaps->AddOption("RE_TWO_LAP", 0, 2, 0, -1, true);
	menu->NumLaps->AddOption("RE_THREE_LAP", 0, 3, 0, -1, true);
	menu->NumLaps->AddOption("RE_FOUR_LAP", 0, 4, 0, -1, true);
	menu->NumLaps->SelectValue(NumLaps);

#line 909
	menu->RaceType = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->RaceType->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetLapsGroup, this);
	menu->RaceType->AddOption("CM_cp_ordered", 0, mcRaceConfig::TYPE_ORDERED, 0, -1, true);
	menu->RaceType->AddOption("CM_cp_unordered", 0, mcRaceConfig::TYPE_UNORDERED, 0, -1, true);
	menu->RaceType->SelectValue(RaceType - Timer);

#line 915
	menu->Weather = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->Weather->SetNext(menu->RaceType);
	menu->Weather->AddOption("RO_Clear", 0, 0, 0, -1, true);
	menu->Weather->AddOption("RO_Rain", 0, 2, 0, -1, true);
	menu->Weather->AddOption("RO_Fog", 0, 1, 0, -1, true);
	menu->Weather->SelectValue(Weather);

#line 924
	menu->TimeOfDay = NEW mcUiFlowControl::SelectionGroup(200, -1);
	menu->TimeOfDay->SetNext(menu->Weather);
	menu->TimeOfDay->AddOption("RO_Dusk", "ui_icon_time_dusk", 2, 0, -1, true);
	menu->TimeOfDay->AddOption("RO_Midnight", "ui_icon_time_midnight", 1, 0, -1, true);
	menu->TimeOfDay->AddOption("RO_Dawn", "ui_icon_time_dawn", 0, 0, -1, true);
	menu->TimeOfDay->SelectValue(TimeOfDay);

#line 934
	menu->Pages = NEW mcUiFlowControl::SelectionGroup(100, 0);
	menu->Pages->SetNextMethod((mcUiFlowControl::SelectionGroup::NextMethod)&mcRaceEditor::GetOpponentsGroup, this);
	menu->Pages->AddOption("RE_RACE_OPTIONS", 0, -1, menu->TimeOfDay, -1, true);
	menu->Pages->AddOption("RE_OPPONENT_OPTIONS", 0, -1, menu->NumOpponents, -1, true);
	menu->Pages->Unknown50 = true;

#line 940
	menu->TestCar = NEW mcUiFlowControl::SelectionGroup(100, 0);
	for (int car = 0; car < 32; car++) {
		const char *carName = CarNames[car];
		formatf(name, sizeof(name), "CM_%s", carName);
		datRef<mcUiFlowControl::SelectionOption> option;
		option = menu->TestCar->AddOption(name, 0, -1, 0, -1, true).Option;
		option->SetValue(car);
		option->Disabled = !progress.IsCarUnlocked(car);
		option->FUN_004b28c0(car);
		menu->CarVehicles->AddVehicle(0, carName, 0, car);
	}
	menu->TestCar->SelectValue(CurrentRace.Players[0].Car);

#line 959
	menu->Races = NEW mcUiFlowControl::SelectionGroup(100, 0);
	menu->Races->AddOption("", 0, 0, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 0].Name), true);
	menu->Races->AddOption("", 0, 1, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 1].Name), true);
	menu->Races->AddOption("", 0, 2, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 2].Name), true);
	menu->Races->AddOption("", 0, 3, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 3].Name), true);
	menu->Races->AddOption("", 0, 4, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 4].Name), true);
	menu->Races->AddOption("", 0, 5, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 5].Name), true);
	menu->Races->AddOption("", 0, 6, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 6].Name), true);
	menu->Races->AddOption("", 0, 7, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 7].Name), true);
	menu->Races->AddOption("", 0, 8, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 8].Name), true);
	menu->Races->AddOption("", 0, 9, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 9].Name), true);
	menu->Races->AddOption("", 0, 10, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 10].Name), true);
	menu->Races->AddOption("", 0, 11, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 11].Name), true);
	menu->Races->AddOption("", 0, 12, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 12].Name), true);
	menu->Races->AddOption("", 0, 13, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 13].Name), true);
	menu->Races->AddOption("", 0, 14, 0, -1, true).Option->SetText(UNICODE_COPY(EditorRaces.Races[EditorCity * mcEditorRaces::RacesPerCity + 14].Name), true);

	menu->RaceFlowControl->SetFirstGroup(menu->Races);
	menu->RaceFlowControl->Reset();
	menu->CarFlowControl->SetFirstGroup(menu->TestCar);
	menu->CarFlowControl->Reset();
	menu->FlowControl->SetFirstGroup(menu->Pages);
	menu->FlowControl->Reset();

	Base->Init();
	Base->Load();
	menu->TextMenu->FUN_00453660();
	menu->CarMenu->FUN_00453660();
	menu->CarHeading->Hide(false);
	menu->RaceMenu->FUN_00453660();
	menu->CarVehicles->PrepareForUsage();
	Font = txtGetFontTex("navigator_large", false);
	SmallFont = txtGetFontTex("arial12", false);
}
