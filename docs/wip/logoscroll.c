// Functions of src/mcfe/logoscroll.c that are not EXACT yet; they need its includes and definitions.

// Update: right size and frame, about 100 lines, mostly ecx and edx: retail keeps -1 in ecx while a new logo is made. The end of the loop (Position) and the two additions in frand(min, max) have another x87 order. 10 variants.
// 0x0043C0C0
void mcFeLogoScroll::Update()
{
	uiWidget::Update();
	CarStats = static_cast<mcFeCarStats *>((uiWidget *)uiBase::Get()->Find(mcFeNames::CentralCarStats, "mcFeCarStats"));
	Opacity = CarStats->GetOpacity();
	Texture = CarStats->GetLogo();
	float time = datTimeManager::GetElapsedTime();
	for (int i = 0; i < LayerCount; i++) {
		Layer &layer = Layers[i];
		if (layer.NewLogo != -1) {
			Logo &logo = layer.Logos[layer.NewLogo];
			if (layer.NewLogoFits) {
				logo.State = StateStart;
				layer.Count++;
			} else {
				logo.State = StateFree;
				layer.LastBirth = time - layer.RespawnTime + 0.01f;
			}
			layer.NewLogo = -1;
		}
		if (time - layer.LastBirth > layer.RespawnTime && layer.FreeLogo != -1 && layer.Count < layer.MaxCount && Texture && layer.NewLogo == -1) {
			Logo &logo = layer.Logos[layer.FreeLogo];
			logo.Birth = time;
			logo.ColorVar.x = Random.frand(layer.ColorVar);
			logo.ColorVar.y = Random.frand(layer.ColorVar);
			logo.ColorVar.z = Random.frand(layer.ColorVar);
			logo.ColorVar.w = Random.frand(layer.OpacityVar);
			logo.Death = layer.Life == 0.0f ? 0.0f : layer.Life + Random.frand(layer.LifeVar) + time;
			logo.SpeedVar.Set(Random.frand(layer.SpeedXVar), Random.frand(layer.SpeedYVar));
			if (layer.SpeedSizeRelationship) {
				Vector2 speed(layer.SpeedXVar, layer.SpeedYVar);
				logo.ScaleVar = (Mag(logo.SpeedVar.x, logo.SpeedVar.y) / Mag(speed.y, speed.x) * 2.0f - 1.0f) * layer.ScaleVar;
			} else {
				logo.ScaleVar = Random.frand(layer.ScaleVar);
			}
			logo.Texture = Texture;
			float scale = layer.Scale + logo.ScaleVar;
			logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
			float x = Random.frand((float)layer.BirthBox.X, layer.BirthBox.X + layer.BirthBox.W - logo.Size.x);
			float y = Random.frand((float)layer.BirthBox.Y, layer.BirthBox.Y + layer.BirthBox.H - logo.Size.y);
			logo.Start.Set(x, y);
			logo.Position = logo.Start;
			logo.State = StateNew;
			layer.NewLogo = layer.FreeLogo;
			logo.Visibility = 0.0f;
			layer.FreeLogo = -1;
			layer.NewLogoFits = true;
			layer.LastBirth = time;
		}
		for (int j = 0; j < MaxLogos; j++) {
			Logo &logo = layer.Logos[j];
			bool dying = false;
			bool changed = false;
			if (logo.Death != 0.0f && logo.Death - layer.FadeOutSpeed < time)
				dying = true;
			if (logo.State != StateFree && (layer.LifeBox.X > logo.Position.x || layer.LifeBox.Y > logo.Position.y ||
				logo.GetRight() > layer.LifeBox.X + layer.LifeBox.W || logo.GetBottom() > layer.LifeBox.Y + layer.LifeBox.H))
				dying = true;
			if (Texture != logo.Texture)
				changed = true;
			if (layer.NewLogo != -1 && logo.State != StateFree && logo.State != StateNew) {
				// Both fit side by side in the rectangle around them if they do not touch.
				const Logo &other = layer.Logos[layer.NewLogo];
				float left = logo.Position.x < other.Position.x ? logo.Position.x : other.Position.x;
				float right = logo.GetRight() > other.GetRight() ? logo.GetRight() : other.GetRight();
				float top = logo.Position.y < other.Position.y ? logo.Position.y : other.Position.y;
				float bottom = logo.GetBottom() > other.GetBottom() ? logo.GetBottom() : other.GetBottom();
				if (right - left < layer.ParticleBorder + logo.Size.x + other.Size.x &&
					bottom - top < layer.ParticleBorder + other.Size.y + logo.Size.y)
					layer.NewLogoFits = false;
			}
			switch (logo.State) {
				case StateFree:
					layer.FreeLogo = j;
					break;
				case StateWaiting:
					if (dying) {
						logo.State = StateFree;
						layer.Count--;
					} else if (time - logo.StateStart > logo.StateLength) {
						logo.State = StateFadeIn;
					}
					break;
				case StateFadingIn: {
					float progress = (time - logo.StateStart) / logo.StateLength;
					if (dying) {
						logo.StateStart = time - (1.0f - progress) * layer.FadeOutSpeed;
						logo.StateLength = layer.FadeOutSpeed;
						logo.State = StateDying;
					} else if (changed) {
						logo.StateStart = time - (1.0f - progress) * layer.FadeOutSpeed;
						logo.StateLength = layer.FadeOutSpeed;
						logo.State = StateFadingOut;
					} else if (progress > 1.0f) {
						logo.Visibility = 1.0f;
						logo.State = StateShown;
					} else {
						logo.Visibility = EaseInOut(Max(progress, 0.0f));
					}
					break;
				}
				case StateShown:
					if (dying)
						logo.State = StateDie;
					else if (changed)
						logo.State = StateFadeOut;
					else
						logo.Visibility = 1.0f;
					break;
				case StateFadingOut: {
					float left = 1.0f - (time - logo.StateStart) / logo.StateLength;
					if (left < 0.0f) {
						logo.Visibility = 0.0f;
						if (dying) {
							logo.State = StateFree;
							layer.Count--;
						} else {
							logo.State = StateFadedOut;
						}
					} else {
						logo.Visibility = EaseInOut(Min(left, 1.0f));
					}
					break;
				}
				case StateDying: {
					float left = 1.0f - (time - logo.StateStart) / logo.StateLength;
					if (left < 0.0f) {
						logo.Visibility = 0.0f;
						logo.State = StateFree;
						layer.Count--;
					} else {
						logo.Visibility = EaseInOut(Min(left, 1.0f));
					}
					break;
				}
				case StateDie:
					logo.State = StateDying;
					logo.StateStart = time;
					logo.StateLength = layer.FadeOutSpeed;
					break;
				case StateFadeOut:
					logo.State = StateFadingOut;
					logo.StateStart = time;
					logo.StateLength = layer.FadeOutSpeed;
					break;
				case StateFadeIn:
					if (Texture) {
						logo.State = StateFadingIn;
						logo.StateStart = time;
						logo.Visibility = 0.0f;
						logo.StateLength = layer.FadeInSpeed;
						logo.Texture = Texture;
						float scale = layer.Scale + logo.ScaleVar;
						logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
					}
					break;
				case StateStart:
					if (Texture) {
						logo.State = StateWaiting;
						logo.StateStart = time;
						logo.Visibility = 0.0f;
						logo.StateLength = layer.FadeInDelay;
						logo.Texture = Texture;
						float scale = layer.Scale + logo.ScaleVar;
						logo.Size.Set(Texture->Width * scale, Texture->Height * scale);
					}
					break;
				case StateFadedOut:
					logo.State = StateStart;
					break;
			}
			if (logo.State != StateFree) {
				Vector2 speed(layer.SpeedX, layer.SpeedY);
				speed.Add(logo.SpeedVar);
				Vector2 way;
				way.Scale(speed, time - logo.Birth);
				logo.Position.Add(way, logo.Start);
			}
		}
	}
}
