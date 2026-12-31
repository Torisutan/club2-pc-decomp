// 10 variants: ours keeps the constant 0 in ebp, retail does not and has the shaders in ebx and i in ebp
// 0x004D87E0
void mcRider::LoadPaints(gfxModel *model, const char *name, bool isPlayer)
{
	if (!model)
		return;
	gfxShader **shaders = model->Shaders;
	char playerName[80];
	if (isPlayer)
		formatf(playerName, sizeof(playerName), "%s_player", name);
	else
		formatf(playerName, sizeof(playerName), "%s_rider", name);
	PlayerTexture = gfxGetTexture(playerName, true, false);
	for (int i = 0; i < model->ShaderCount; i++) {
		gfxTexture *texture = shaders[i]->Texture0;
		bool palettized = false;
		if (!texture)
			continue;
		OwnTexture = texture;
		if (PlayerTexture) {
			shaders[i]->Texture0 = PlayerTexture;
			texture = PlayerTexture;
		}
		if (!texture)
			continue;
		int magic;
		const char *textureName;
		if (CurrentRace.UseResources && (textureName = FUN_00615130(texture, &magic)) != 0)
			palettized = true;
		else if ((textureName = texture->Name) == 0)
			continue;

		char buffer[64];
		strncpy(buffer, textureName, sizeof(buffer) - 1);
		char *caret = strrchr(buffer, '^');
		if (caret)
			*caret = 0;
		unsigned char paint;
		for (paint = 0; paint < MaxPaints; paint++) {
			char paintName[256];
			formatf(paintName, sizeof(paintName), "%s-%c", buffer, 'a' + paint);
			if (palettized) {
				if (FUN_00614ef0(paintName, MAKE_MAGIC('P', 'A', 'L', '0')))
					Paints[paint] = gfxLoadPalettizedTexture(paintName, true, true);
				else
					Paints[paint] = 0;
			} else {
				Paints[paint] = gfxGetTexture(paintName, true, true);
			}
			if (!Paints[paint])
				break;
			Paints[paint]->Unknown00 = 1;
		}
		if (paint > 0) {
#line 1953
			TextureName = StringDuplicate(buffer, __FILE__, __LINE__);
			CurrentTexture = OwnTexture;
			NumPaints = paint;
			shaders[i]->Texture0 = Paints[0];
		}
	}
}

// 10 variants: only the order of the squares in the length of the normal differs
// 0x004D8150
bool mcRider::Virtual30(phImpact *impact, phInst *other)
{
	if (Ragdoll) {
		if (Animation && PHLEVEL->States[other->LevelIndex] == phLevel::STATE_FIXED) {
			// The average of the normals, or the first one if they point against each other.
			const Vector3 &first = impact->Contacts[0].Normal;
			Vector3 normal = first;
			int i;
			for (i = 1; i < impact->NumContacts; i++)
				normal.Add(impact->Contacts[i].Normal);
			if (i > 1) {
				float mag = normal.Mag();
				if (mag > 0.001f)
					normal.Scale(1.0f / mag);
				else
					normal = first;
			}
			Up.Negate(normal);
			if (Action == CRASH_FLYING || Action == FLY_OVER || Action == FLY_FRONT || Action == FLY_BACK || Action == FLY_LEFT || Action == FLY_RIGHT) {
				if (Action == FLY_OVER)
					SetAction(IMPACT_OVER, PLAY_HOLD);
				else if (Action == FLY_FRONT)
					SetAction(IMPACT_FRONT, PLAY_HOLD);
				else if (Action == FLY_BACK)
					SetAction(IMPACT_BACK, PLAY_HOLD);
				else if (Action == FLY_LEFT)
					SetAction(IMPACT_LEFT, PLAY_HOLD);
				else if (Action == FLY_RIGHT)
					SetAction(IMPACT_RIGHT, PLAY_HOLD);
				else
					SetAction(CRASH_CRINGE, PLAY_ONCE);
				WipeoutSound->Play(AUDIOMGR->CarImpactGroup);
				return true;
			}
		}
	} else if (!Animation && CarSim->Mode == vehCarSim::MODE_DRIVE) {
		Vector3 impulse(impact->GetTotalImpulse(CarSim->GetInst()));
		float mag = impulse.Mag();
		if (mag < 500.0f)
			return false;
		if (CarSim->Speed < 5.0f)
			return false;
		const phInst *inst = CarSim->GetInst();
		float side = impulse.Dot(inst->Matrix.a);
		if (mag > 700.0f) {
			if (impulse.Dot(inst->Matrix.c) > 560.0f) {
				if (Steer != STEER_FORWARD && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_FORWARD;
					BlendRate = 6.0f;
				}
			} else if (side > 70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_LEFT;
					BlendRate = 4.0f;
				}
			} else if (side < -70.0f) {
				if (NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_RIGHT;
					BlendRate = 4.0f;
				}
			} else {
				if (NextSteer != STEER_SLOW && NextSteer != STEER_FORWARD && NextSteer != STEER_LEFT && NextSteer != STEER_RIGHT) {
					NextSteer = STEER_SLOW;
					BlendRate = 4.0f;
				}
			}
		}
		if (other && (other->GetArchetype()->TypeFlags & 0x200)) {
			if (fabsf(side) > 350.0f)
				SetAction(IMPACT_LEG_FLAIL, PLAY_ONCE);
			else if (side > 70.0f)
				SetAction(IMPACT_ARM_LEFT, PLAY_ONCE);
			else if (side < -70.0f)
				SetAction(IMPACT_ARM_RIGHT, PLAY_ONCE);
		}
	}
	return true;
}
