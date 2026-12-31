// Differs: the exe stores the 0 of y after x * CellSize, here before it (10 variants).
// 0x00517D60
void CellToPosition(int x, int z, Vector3 &center)
{
	float half = CellSize * 0.5f;
	center.Set(x * CellSize + half, 0.0f, z * CellSize + half);
}

// Differs: the exe keeps count in a register and jumps out with jne/jmp instead of je (10 variants).
// 0x00518130
void mcLevel::FindLightsInCell(int x, int z, const Vector3 &position, mcLight **lights, float *distances, int count)
{
	for (mcLight *light = Lights[z * CellsX + x]; light; light = light->Next) {
		if (position.y < light->Position.y) {
			float dx = light->Position.x - position.x;
			float dy = light->Position.y - position.y;
			float dz = light->Position.z - position.z;
			float distance = dx * dx + dy * dy + dz * dz;
			if (distance > FarthestDistance && NumFoundLights == count) {
				// All that have been found are nearer.
			} else {
				if (NumFoundLights < count) {
					lights[NumFoundLights] = light;
					distances[NumFoundLights] = distance;
					if (Unknown006C2630 > distance) {
						Unknown006C2630 = distance;
						FarthestDistance = distance;
						FarthestLight = NumFoundLights;
					}
					NumFoundLights++;
				} else {
					lights[FarthestLight] = light;
					distances[FarthestLight] = distance;
					for (int i = 0; i < NumFoundLights; i++) {
						if (distances[i] > distance)
							FarthestLight = i;
					}
					Unknown006C2630 = distances[FarthestLight];
					FarthestDistance = Unknown006C2630;
				}
			}
		}
	}
}

// Differs: the exe has the store of color.x between the two factors 0.02 and AmbientTweakConstant swapped (stopped, more than 10 variants).
// 0x005198F0
Vector4 mcLevel::GetLight(const Vector3 &position, float brightness, int count)
{
	mcLight *lights[20];
	FindLights(position, lights, 2);
	int i;
	for (i = 0; i < 2; i++) {
		if (lights[i])
			lights[i]->Apply(i, position, brightness);
	}
	FindLights(position, lights, count);
	Vector4 color(Conditions.AmbientLight);
	for (i = 0; i < count; i++) {
		mcLight *light = lights[i];
		if (light && !(light->Position.y < position.y)) {
			float dx = light->Position.x - position.x;
			float dy = light->Position.y - position.y;
			float dz = light->Position.z - position.z;
			float radius = Conditions.AmbientTweakRadius;
			float intensity = 1.0f - (dx * dx + dy * dy + dz * dz) / (radius * radius);
			if (intensity < 0.0f)
				intensity = 0.0f;
			else if (intensity > 1.0f)
				intensity = 1.0f;
			Vector4 add;
			add = light->Type->Color;
			add.Scale(intensity * (light->Type->Intensity * 0.02f) * Conditions.AmbientTweakConstant);
			color.Add(add);
		}
	}
	color.Scale(brightness);
	if (color.x > 1.0f)
		color.x = 1.0f;
	if (color.y > 1.0f)
		color.y = 1.0f;
	if (color.z > 1.0f)
		color.z = 1.0f;
	SetSun(2);
	gfxRenderState::SetAmbient(PackColor((const Vector3 &)color));
	return color;
}
