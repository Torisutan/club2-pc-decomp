#include "snd_control/control3d.h"
#include "snd_control/Soundvoice.h"
#include "snd_control/manager.h"
#include "agesnd/system.h"

bool snd3DControl::HardwarePositional;
int snd3DControl::ListenerCount;
bool snd3DControl::HardwareDoppler;
sndListener snd3DControl::Listeners[MaxListeners];

float snd3DControl::DefaultOuterRadius = 100.0f;
float snd3DControl::DefaultInnerRadius = 10.0f;
float snd3DControl::DopplerFactor = 1.0f;

// 0x005D5CF0
snd3DControl::~snd3DControl()
{
}

// 0x005D5F80
void snd3DControl::Update(unsigned short changes)
{
	sndControl::Update(changes);
	if (HardwarePositional) {
		if ((changes & PositionChanged) && Voice) {
			if (ListenerCount == 0) {
				Voice->SetRelativePosition(Position.x, Position.y, Position.z);
			} else if (ListenerCount <= sndSystem::Caps.ListenerCount) {
				Voice->SetPosition(Position.x, Position.y, Position.z);
			} else {
				Vector3 position;
				const sndListener &listener = Listener < ListenerCount ? Listeners[Listener] : Listeners[0];
				listener.Matrix.UnTransform(Position, position);
				Voice->SetRelativePosition(position.x, position.y, position.z);
			}
		}
		if ((changes & RadiusChanged) && Voice)
			Voice->SetRadius(InnerRadius, OuterRadius);
	}
}

// 0x005D6040
void snd3DControl::Stop()
{
	sndControl::Stop();
	Idle = true;
}

// 0x005D6050
float snd3DControl::GetVolume()
{
	float volume = Volume;
	return volume * DistanceVolume;
}

// 0x005D6060
void snd3DControl::ComputeSquaredRadius()
{
	OuterRadius2 = OuterRadius * OuterRadius;
	Changes |= RadiusChanged;
}

// 0x005D6080
void snd3DControl::SetListener(const Matrix34 &matrix, const Vector3 *position, bool moved)
{
	if (sndManager::Instance->IsEnabled()) {
		if (ListenerCount >= MaxListeners)
			ListenerCount = 0;
		if (HardwarePositional)
			sndSystem::SetListener(ListenerCount, matrix);
		Listeners[ListenerCount].Matrix = matrix;
		if (position)
			Listeners[ListenerCount].Position = *position;
		else
			Listeners[ListenerCount].Position = matrix.d;
		Listeners[ListenerCount].Moved = moved;
		ListenerCount++;
	}
}

// 0x005D61A0
void sndListener::Update()
{
	LastPosition = Position;
	LastMatrix = Matrix;
	Moved = false;
}

// 0x005D6210
void sndListener::Reset()
{
	Position.Zero();
	LastPosition.Zero();
	Matrix.Identity();
	LastMatrix.Identity();
	Moved = false;
}

// 0x005D6410
void snd3DControl::Update()
{
	if (Idle) {
		LastPosition = Position;
		return;
	}

	UpdateSound();
	LastPosition = Position;
	if (Changes && State == Stopped) {
		if (IsLooped()) {
			if (DistanceVolume != 0.0f)
				sndControl::Play();
		} else {
			Idle = true;
		}
	} else {
		sndControl::Update();
	}
}

// 0x005D6490
void snd3DControl::SetRadius(float inner, float outer)
{
	if (outer < inner) {
		OuterRadius = inner * 8.0f;
	} else {
		if (inner < 0.25f)
			InnerRadius = 0.25f;
		else
			InnerRadius = inner;
		OuterRadius = outer;
	}
	ComputeSquaredRadius();
}

// 0x005D64F0
void snd3DControl::UpdateListeners()
{
	for (int i = 0; i < ListenerCount; i++)
		Listeners[i].Update();
	ListenerCount = 0;
}

// 0x005D6520
sndListener::sndListener()
{
	Reset();
}

// 0x005D6530
snd3DControl::snd3DControl(const char *name) : sndControl(name)
{
	SetRadius(DefaultInnerRadius, DefaultOuterRadius);
	DopplerScale = 1.0f;
	DistanceVolume = 0.0f;
	Flags = 0;
	Position.Set(ORIGIN);
	LastPosition.Set(ORIGIN);
	Idle = true;
	Listener = 0;
	Positional = true;
}

// 0x005D65B0
snd3DControl::snd3DControl()
{
	SetRadius(DefaultInnerRadius, DefaultOuterRadius);
	DopplerScale = 1.0f;
	DistanceVolume = 0.0f;
	Flags = 0;
	Position.Set(ORIGIN);
	LastPosition.Set(ORIGIN);
	Idle = true;
	Listener = 0;
	Positional = true;
}

// 0x005D6630
void snd3DControl::Play()
{
	if (Flags & PanMode)
		Positional = false;
	else
		Positional = true;
	if (Changes & (PositionChanged | RadiusChanged))
		UpdateSound();
	if (DistanceVolume != 0.0f) {
		Idle = false;
		sndControl::Play();
	} else {
		Idle = !IsLooped();
	}
}
