// Not exact yet, so not part of src/. Belongs into src/mcraceed/raceeditor.cpp, each at the place of its address.

// The frame differs: ours is aligned to 8 bytes (and esp, -8), retail's is not, so all offsets and registers differ. The instructions and
// their order are the same but for one product. Without one of the four Normalize calls ours is not aligned either. That position is a
// Vector2 by value is proven by the exact caller, 0x0040F990.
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

// Same steps. Retail makes copies of the pointer to y or the text in other registers, and expands UNICODE_COPY for the last "--" as well.
// Our name. The name of the race and what the current point is, below the enlarged part of the map.
// 0x00410250
void mcRaceEditor::DrawInfo()
{
	USES_UNICODE;
	txtFormat format;
	unsigned int color = PackColor((int)(CommandColor.x * 255.0f), (int)(CommandColor.y * 255.0f), (int)(CommandColor.z * 255.0f), PointAlpha);
	unsigned int titleColor = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), PointAlpha);
	txtFontTex *font = SmallFont;
	format.Color = titleColor;
	mcRacePoint &point = Points[CurrentPoint];
	int border = Width - ZoomLeft - ZoomSize;
	int width = 0;
	int height;
	format.SetPosition(0, 0);
	format.Flags = txtFormat::CENTER | txtFormat::WORD_WRAP;
	format.Left = ZoomLeft - border;
	format.Right = Width;
	const wchar_t *text = STRINGTABLE.Get("RE_RaceName")->Text;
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
	text = STRINGTABLE.Get("HS_short_Checkpoint")->Text;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Color = color;
	y += 17;
	format.SetPosition(0, 0);
	if (point.Checkpoint == 0) {
		text = STRINGTABLE.Get("RE_StartLine")->Text;
	} else if (point.Checkpoint == mcRacePoint::GetCount() - 1 && mcRacePoint::GetCount() > 0) {
		text = STRINGTABLE.Get("RE_FinishLine")->Text;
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
		swprintf(time, timeFormat, STRINGTABLE.Get("RE_TimeColon")->Text, seconds);
		font->Draw(0.0f, (float)y, time, 1.0f, 1.0f, &format, false, 0);
	} else {
		formatf(buffer, sizeof(buffer), "--");
		text = UNICODE_COPY(buffer);
		font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	}
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("RE_Ai")->Text;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	format.Color = color;
	y += 17;
	format.SetPosition(0, 0);
	if (HasPlacedPoint())
		text = STRINGTABLE.Get("RE_Disabled")->Text;
	else
		text = STRINGTABLE.Get("RE_Enabled")->Text;
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
}
