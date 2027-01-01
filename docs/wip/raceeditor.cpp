// Not exact yet, so not part of src/. Belongs into src/mcraceed/raceeditor.cpp, each at the place of its address.

// The frame differs: ours is aligned to 8 bytes (and esp, -8), retail's is not, so all offsets and registers differ. The size of the frame is the same.
// Without one of the four Normalize calls ours is not aligned either. In the first branch the exe multiplies way.y only after the distance, and it
// takes the (int) of the point before the one of the cursor. That position is a Vector2 by value is proven by the exact caller, 0x0040F990.
// Tried: asinf once after the branches, a copy of the point, way with Set or Subtract, distance and angle outside the loop, Dist before Normalize
// (frame 0x3c), angle before distance, locals for the two int, the conditions the other way round, cost without a local.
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
			if ((int)x >= (int)position.x)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.29578f;
		} else if (direction == MOVE_RIGHT) {
			if ((int)x <= (int)position.x)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.y) * 57.29578f;
		} else if (direction == MOVE_UP) {
			if ((int)y >= (int)position.y)
				continue;
			Vector2 way(Points[i].ScreenPosition.x - position.x, Points[i].ScreenPosition.y - position.y);
			way.Normalize();
			distance = position.Dist(Points[i].ScreenPosition);
			angle = asinf(way.x) * 57.29578f;
		} else if (direction == MOVE_DOWN) {
			if ((int)y <= (int)position.y)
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

// 4 lines differ, only registers: retail has the intersection in eax for GetRoad, this in edx. About 15 variants without effect: a local for the
// intersection, a pointer or a const reference to the point, road by (const) reference, position at the top, index, number or network in a local.
// Round 9: about 20 more compiles. With point.GetIntersection() (now in raceeditor.h) the argument of GetRoad is in eax as in retail, but the
// loads after it are then off by one register (12 lines). Limit reached.
// Round 10: also road->GetRadius() and a const reference to the center (12), the numbers of the rail and the node named (4). Limit reached.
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

// Retail calls mcRaceWay::Create (0x0040BD70); here the compiler expands it, which also changes the registers before it. With a Create that is only
// declared (test only) 2 of 269 instructions differ: the address of the step in the last loop, 4 without a method mcRaceStep::Copy. Needed for that:
// start and current are two variables, numSteps is an unsigned short, index is set before last. Tried to keep Create from being expanded: constructor of
// mcRaceStep with a list, with Clear(), Set() or setters, Create defined behind the class, a method CreateWay of the editor, 40 more inline calls in the
// function: no effect; an empty destructor of mcRaceStep is wrong. Finds the way from the last checkpoint to one of the points, the one that is reached
// first. Returns which.
// Round 10: default arguments in the constructor of mcRaceStep, Create returning Steps or with a local: no effect. Create is an ordinary method in
// the class that the compiler did not expand: it stands with the constructors of Link and mcRaceWay before the first function of this file. Limit reached.
// 0x00411B80
int mcRaceEditor::FindWay(int way, int numTargets, const int *targets, int from, const int *done)
{
	int result = 0;
	int count = RAILNETWORK->NumRoads + Race->NumPathFindingShortcuts;
#line 4597
	mcRaceStep *steps = NEW mcRaceStep[count];
	int start = Points[from].Intersection;
	steps[start].Node = start;
	steps[start].Active = true;
	steps[start].Previous = -1;
	steps[start].Length = -1.0f;
	Unknown2C8 = false;
	int current = start;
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

	int index = Points[targets[result]].Intersection;
	int last = steps[index].Previous;
	unsigned short numSteps = 1;
	while (last >= 0) {
		last = steps[last].Previous;
		numSteps++;
	}
	Ways[way].Create(numSteps);
	Ways[way].NumSteps = numSteps;
	index = Points[targets[result]].Intersection;
	for (int k = numSteps - 1; k >= 0; k--) {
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

// 2 lines differ: retail has the lea of name before the push of "red". No effect: 0 for false, a pointer to name, &name[0], name declared before path,
// stream declared before, extension in a local or a static array.
// 0x00411EC0
void mcRaceEditor::SaveRace(const mcEditorRace &race)
{
	char path[128];
	GetUserdataFolder(path, sizeof(path));
	char name[256];
	switch (EditorCity) {
	case mcRaceConfig::CITY_LA:
		formatf(name, sizeof(name), "%s/%sLA%d", path, Options.PlayerName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_PARIS:
		formatf(name, sizeof(name), "%s/%sParis%d", path, Options.PlayerName, EditorRaceIndex);
		break;
	case mcRaceConfig::CITY_TOKYO:
		formatf(name, sizeof(name), "%s/%sTokyo%d", path, Options.PlayerName, EditorRaceIndex);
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

// All instructions are right, 26 lines have other stack slots. Retail: scale 0x10, height and the temporary for SetScreenPosition 0x14/0x18, the
// unscaled x 0x1C, the scaled y and point.y share 0x24, width 0x28. Tried: point with Set, declared before map, map with its constructor, point passed
// itself, two floats in place of point, point.Scale(map, scale) with point.Add(MapOffset) (all slots, 34 lines). Finds out where the points are on the
// screen.
// Round 10, about 13 variants: one Vector2 with Add, += or Set 80 lines (frame 8 bytes too small), floats x and y with a point 73 to 112,
// the constructor with Set 34: none better. Limit reached.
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

// Only two registers differ: retail has the current point in ebx and the place in the loops in ebp, here it is the other way around. Tried, 10 variants:
// one i for both loops, a pointer to the point, no other, next inside the if. Gives the current checkpoint a later or an earlier place in the order.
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

// Frame right, 232 instructions, retail 233, 43 lines differ (11 without registers). First difference: retail loads Ways into eax before it saves ebx,
// ebp and edi. Then retail keeps way in ebx from the top and has i + 1 on the stack in the first loop. 16 variants: from shared by both parts and a
// separate one in the first (this one) is nearest; one variable for way and from: 85 lines, 13 without registers; no effect: if (Ways) before the
// delete, a return at the top, one i. Finds the ways between the checkpoints. In a race without an order each way leads to the checkpoint that is the
// nearest then.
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
		int from = 0;
		if (RaceType != 7 && RaceType != 8 && RaceType != 9) {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			int count = mcRacePoint::GetCount() - 2;
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
			int current = FUN_0040dfe0(0);
			int way;
			for (way = 0; way < count; way++) {
				int found = FindWay(way, count, targets, current, done);
				current = targets[found];
				done[found] = 1;
			}
			done[0] = 0;
			{
				int target = FUN_0040dfe0(mcRacePoint::GetCount() - 1);
				FindWay(way, 1, &target, current, done);
			}
		} else {
			int targets[MaxCheckpoints];
			int done[MaxCheckpoints];
			for (int i = 0; i < mcRacePoint::GetCount() - 1; i++) {
				done[i] = 0;
				targets[i] = FUN_0040dfe0(i + 1);
			}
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

// Same instructions and the same registers; only places on the stack differ: retail has maxWidth, x, font in this order from esp+0x20, ours x, font,
// maxWidth. What helped: text set from GetText() in each branch, one x for all branches, left = x - 18 in the last one, top after maxWidth. No effect:
// the place of the declarations of font, x and maxWidth, maxWidth = 236 in the last branch. About 20 variants in round 9. The comment above it in the
// source: fades in the question or the message.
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
	int maxWidth = 0;
	int top = y - 10;
	unsigned int selected = DialogAlpha << 24 | 0xffffff;
	int left = 0;
	int boxHeight;
	int width, height;
	int x;
	float textY;
	if (Dialog == DIALOG_EXIT) {
		for (int i = 0; i < 3; i++) {
			format.SetBox(0, 1000, 100, Width - 100);
			format.SetAlign(txtFormat::CENTER);
			format.Flags |= txtFormat::WORD_WRAP;
			format.SetPosition(0, 0);
			const wchar_t *text;
			if (i == 0)
				text = STRINGTABLE.Get("AreYouSure")->GetText();
			else if (i == 1)
				text = STRINGTABLE.Get("Yes")->GetText();
			else
				text = STRINGTABLE.Get("No")->GetText();
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			x = Width / 2 - width / 2;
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
			const wchar_t *text;
			if (i == 1)
				text = STRINGTABLE.Get("RE_CHANGE_RACENAME")->GetText();
			else
				text = STRINGTABLE.Get("RE_KEEP_DEFAULT_NAME")->GetText();
			if (DialogItem == i)
				format.Color = selected;
			else
				format.Color = PackColor((int)(SecondColor.x * 255.0f), (int)(SecondColor.y * 255.0f), (int)(SecondColor.z * 255.0f), DialogAlpha);
			font->Measure(width, height, text, 1.0f, 1.0f, &format);
			textY = (float)y;
			x = Width / 2 - width / 2;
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
			x = Width / 2 - 100;
			font->Draw((float)x, (float)y, text, 1.0f, 1.0f, &format, false, 0);
			left = x - 18;
			boxHeight = height + 20;
			gfxRenderState::SetTexture(BorderTexture);
			gfxDrawRect(left, top, left + 236, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
		}
		return;
	}
	gfxRenderState::SetTexture(BorderTexture);
	gfxDrawRect(left, top, left + maxWidth, top + boxHeight, 0, 128, 128, 0, selected, 0, 0, 0.0f);
}

// The name of the race and what the current point is, below the enlarged part of the map. Our name. Same steps, frame right, 537 of 548 instructions.
// First difference: retail loads Points into a register before the addition for point. The main one: retail expands UNICODE_COPY for the last "--", ours
// calls AsciiToUnicode, and the registers after it differ. It is a limit for the whole function: with strcpy in place of formatf there, ours is expanded
// too. Round 9, about 25 variants: y += 17 after SetPosition and UNICODE_COPY as the argument of Draw put 50 lines right. No effect: Text, texts without
// a variable, X and Y in place of SetPosition, the condition inverted, CurrentPoint or Points in a local.
// Round 10, 7 variants: a getter or an index expression for the point, while in place of do: no effect; the text chosen inside STRINGTABLE.Get 93
// lines, strcpy for the last "--" 101, and it is not expanded there now. Limit reached.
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
	format.Flags = 0;
	format.Color = color;
	format.Left = 0;
	format.SetPosition(0, 0);
	y += 17;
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
		font->Draw(0.0f, (float)y, UNICODE_COPY(buffer), 1.0f, 1.0f, &format, false, 0);
	}
	y += 25;
	format.SetPosition(0, 0);
	format.Color = titleColor;
	text = STRINGTABLE.Get("RE_Ai")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
	y += 17;
	format.Color = color;
	format.SetPosition(0, 0);
	if (HasPlacedPoint())
		text = STRINGTABLE.Get("RE_Disabled")->GetText();
	else
		text = STRINGTABLE.Get("RE_Enabled")->GetText();
	font->Draw(0.0f, (float)y, text, 1.0f, 1.0f, &format, false, 0);
}

// Our name. Writes the race as the races of the game are written: one file with the course, the opponents and their way, one with the setting. The path
// is one of the network of the developers. Frame right, 838 instructions, retail 832; without registers and stack slots 22 lines differ. First
// difference: retail has graph in ebp (set to 0 before the test of NumOpponents, in the register that is also the 0 of the call of Create), this in edi
// and the index of the first loop in ebx, and the stream only on the stack, at 0xD8 behind the tokenizer. Ours has ebx, ebp and edi. Written as retail
// (graph = 0 at the top) the stream gets ebx and the frame grows to 0x380. Round 9, 13 more variants: numEdges behind the Put of its name is right; no
// effect: graph or count before the first stream, one stream for both files, no local for the points.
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
		mcUnlocking &progress = PROGRESSMGR->Progress;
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
			tokenizer.Put("\n", 0);
			tokenizer.Put("\t\tnumEdges ", 0);
			int numEdges = count - 1;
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

mcRaceEditor::DrawPoints. All 1,481 instructions and all registers are equal; 120 lines differ, only in the
stack offset of six locals (retail/ours): half size of the enlarged part 0x58/0x5c, point of the first loop and textScale 0x5c/0x58,
y and x of the checkpoint loop 0x24/0x28 and 0x28/0x24, scale 0x30/0x2c, 0x2c/0x30. Frame equal (0xF8).
What brought it here: mcRacePoint::GetIntersection() instead of the member (turns eax/ecx/edx by one), one `i` for the loops,
width/height shared by the first loop, the cursor and the checkpoints (texture size in locals of its own there),
one variable textScale (no iconScale), width/height local in the way loop.
A selected checkpoint is drawn in black with yellow text.
Without effect or worse: x/y, half, color, scale, position, cursor or the point at function level, pointer instead of reference,
order of declarations, getters for the other members, own sizes per loop.
LIMIT FAR EXCEEDED (about 24 older variants and over 130 compiles in round 9, 45 of them random combinations): do not go on with
permutations; only a new idea about which locals retail has.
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
	position.Set(Cursor);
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

	int i;
	int width, height;
	for (i = 0; i < NumPoints; i++) {
		mcRacePoint &point = Points[i];
		if (point.Placed && NumOpponents > 0 || point.Checkpoint >= 0)
			continue;
		gfxRenderState::SetTexture(DotTexture);
		width = DotTexture->Width;
		height = DotTexture->Height;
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
				gfxDrawFont(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.GetIntersection())->LeftRadius);
					gfxDrawFont(100, 30, text, -1);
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
	width = SelectTexture->Width;
	height = SelectTexture->Height;
	int x = (int)cursor.x - width / 2;
	int y = (int)cursor.y - height / 2;
	gfxDrawRect(x, y, x + width, y + height, 0, height, width, 0, cursorColor, 0, 0, 0.0f);
	gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
	cursor.Set(Cursor);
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

	for (i = 0; i < mcRacePoint::GetCount(); i++) {
		txtFontTex *font = SmallFont;
		mcRacePoint &point = Points[Checkpoints[i]];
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
			color = PackColor(0, 0, 0, alpha);
			format.Color = PackColor(255, 252, 0, alpha);
			if (ShowPointIds) {
				char text[25];
				formatf(text, sizeof(text), "Id: %d", point.Intersection);
				gfxDrawFont(30, 30, text, -1);
				if (!point.Placed) {
					formatf(text, sizeof(text), "Rad: %d", (int)RAILNETWORK->GetRoad(point.GetIntersection())->LeftRadius);
					gfxDrawFont(100, 30, text, -1);
				}
			}
		} else {
			format.Color = PackColor(0, 0, 0, alpha);
		}

		int textureWidth = CheckpointTexture->Width;
		int textureHeight = CheckpointTexture->Height;
		height = textureHeight;
		width = textureWidth;
		float scale = point.Scale;
		if (scale >= 1.0f) {
			width = (int)(textureWidth * scale);
			height = (int)(textureHeight * scale);
		}
		int x = (int)point.ScreenPosition.x - width / 2;
		int y = (int)point.ScreenPosition.y - height / 2;
		gfxDrawRect(x, y, x + width, y + height, 0, textureHeight, textureWidth, 0, color, 0, 0, 0.0f);

		gfxRenderState::SetScissorRect(ZoomLeft, ZoomTop, ZoomSize + 4, ZoomSize + 4);
		position = point.ScreenPosition;
		position.Subtract(MapOffset);
		position.Scale(512.0f / MapSize);
		position.Subtract(zoom);
		if (position.x < size && position.x > 0.0f && position.y < size && position.y > 0.0f) {
			float textScale = Zoom * 0.333333f + 1.0f;
			float iconWidth = (float)textureWidth;
			int half = (int)(textScale * iconWidth) / 2;
			int x = (int)(position.x * Zoom) + ZoomLeft;
			int y = (int)(position.y * Zoom) + ZoomTop;
			gfxDrawRect(x - half, y - half, x + half, y + half, 0, textureHeight, textureWidth, 0, color, 0, 0, 0.0f);
			format.SetPosition(0, 0);
			int textWidth, textHeight;
			font->Measure(textWidth, textHeight, text, 1.0f, 1.0f, &format);
			textScale = (textScale * textureWidth - 4.0f) / textHeight;
			font->Measure(textWidth, textHeight, text, textScale, textScale, &format);
			if (textWidth >= half) {
				textScale = (half * 1.4f) * textScale / textWidth;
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
		int step;
		if (NumLaps > 1 && WayTime >= mcRacePoint::GetCount() * 60) {
			WayTime = 0;
			step = 0;
		} else if (NumLaps <= 1 && WayTime >= (mcRacePoint::GetCount() - 1) * 60) {
			WayTime = 0;
			step = 0;
		} else {
			step = WayTime / 60;
		}
		mcRaceWay &way = Ways[step];
		for (i = 0; i < way.NumSteps; i++) {
			gfxRenderState::SetTexture(DotTexture);
			int width = DotTexture->Width;
			int height = DotTexture->Height;
			int node = way.Steps[i].Node;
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
