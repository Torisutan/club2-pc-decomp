// Names: see boundforcefield.h.
#include "ph/boundforcefield.h"
#include "data/timemgr.h"
#include "data/tokenizer.h"
#include "ph/impact.h"
#include "ph/intersection.h"
#include "vector/geometry.h"
#include <float.h>

// 0x005A2280
void phBoundForceField::Reset()
{
	Active = false;
	IsGrowing = false;
	TimeLeft = FLT_MAX;
}

// 0x005A2290
void phBoundForceField::Init()
{
	ForceCoef = 0.0f;
	Position.Zero();
	Radius = 0.0f;
	IsGrowing = false;
	CalculateExtents();
	TimeLeft = FLT_MAX;
	FadeFactor = 1.0f;
}

// 0x005A22C0
void phBoundForceField::CalculateExtents()
{
	Min = Position;
	Max = Position;
	Min.x -= Radius;
	Min.y -= Radius;
	Min.z -= Radius;
	Max.x += Radius;
	Max.y += Radius;
	Max.z += Radius;
	Unknown3C = Radius;
}

// 0x005A2330
phBoundForceField::~phBoundForceField()
{
	if (Active)
		Active = false;
}

// 0x005A2350
void phBoundForceField::Grow(float radius, float stopRadius, float radiusRate)
{
	Radius = radius;
	StopRadius = stopRadius;
	RadiusRate = radiusRate;
	IsGrowing = true;
	CalculateExtents();
}

// 0x005A2380
bool phBoundForceField::Update()
{
	if (!Active)
		return false;
	ForceCoef *= FadeFactor;
	TimeLeft -= datTimeManager::GetSeconds();
	if (TimeLeft < 0.0f || ForceCoef == 0.0f) {
		Active = false;
		return true;
	}
	if (IsGrowing) {
		Radius += datTimeManager::GetSeconds() * RadiusRate;
		if (Radius > StopRadius) {
			Radius = StopRadius;
			IsGrowing = false;
		}
		CalculateExtents();
	}
	return false;
}

// 0x005A30E0
bool phBoundForceField::TestImpact(phImpact *impact)
{
	if (Active) {
		if (impact->BoundB->GetType() == UNKNOWN12)
			return impact->BoundB->Virtual6C(impact);
		return phBound::TestImpact(impact);
	}
	return false;
}

// 0x005A3120
bool phBoundForceField::LoadASCII_v110(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckToken("forcecoef:"))
		ForceCoef = tokenizer.GetFloat();
	else
		ForceCoef = 0.0f;
	if (tokenizer.CheckToken("stopradius:"))
		StopRadius = tokenizer.GetFloat();
	else
		StopRadius = 10.0f;
	if (tokenizer.CheckToken("radiusrate:"))
		RadiusRate = tokenizer.GetFloat();
	else
		RadiusRate = 1.0f;
	if (tokenizer.CheckToken("minforceradius:"))
		MinForceRadius = tokenizer.GetFloat();
	else
		MinForceRadius = 1.0f;
	float duration;
	if (RadiusRate > 0.0f)
		duration = StopRadius / RadiusRate;
	else
		duration = FLT_MAX;
	// The value is not used.
	if (tokenizer.CheckToken("fadefactor:"))
		FadeFactor = tokenizer.GetFloat();
	Duration = TimeLeft = duration;
	FadeFactor = 1.0f;
	if (tokenizer.CheckToken("direction:")) {
		tokenizer.GetVector(Direction);
		Direction.Normalize();
	}
	if (tokenizer.CheckToken("forcetype:"))
		ForceType = tokenizer.GetInt();
	return true;
}

// 0x005A3260
bool phBoundForceField::LoadBinary_v110(datBaseTokenizer &tokenizer)
{
	if (tokenizer.CheckToken("forcecoef:"))
		ForceCoef = tokenizer.GetFloat();
	else
		ForceCoef = 0.0f;
	if (tokenizer.CheckToken("stopradius:"))
		StopRadius = tokenizer.GetFloat();
	else
		StopRadius = 10.0f;
	if (tokenizer.CheckToken("radiusrate:"))
		RadiusRate = tokenizer.GetFloat();
	else
		RadiusRate = 1.0f;
	if (tokenizer.CheckToken("minforceradius:"))
		MinForceRadius = tokenizer.GetFloat();
	else
		MinForceRadius = 1.0f;
	float duration;
	if (RadiusRate > 0.0f)
		duration = StopRadius / RadiusRate;
	else
		duration = FLT_MAX;
	if (tokenizer.CheckToken("fadefactor:"))
		FadeFactor = tokenizer.GetFloat();
	Duration = TimeLeft = duration;
	FadeFactor = 1.0f;
	if (tokenizer.CheckToken("forcetype:"))
		ForceType = tokenizer.GetInt();
	return true;
}

// The exe has one function for both.
// 0x005A3380
bool phBoundForceField::SaveASCII_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcecoef: ");
	tokenizer.Put(ForceCoef);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("stopradius: ");
	tokenizer.Put(StopRadius);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radiusrate: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("minforceradius: ");
	tokenizer.Put(RadiusRate);	// a bug of the original: not MinForceRadius
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("fadefactor: ");
	tokenizer.Put(FadeFactor);
	tokenizer.PutDelimiter("\n");
	if (HasDirection) {
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("direction:");
		tokenizer.Put(Direction);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcetype:");
	tokenizer.Put(ForceType);
	tokenizer.PutDelimiter("\n");
	return true;
}

bool phBoundForceField::SaveBinary_v110(datBaseTokenizer &tokenizer)
{
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcecoef: ");
	tokenizer.Put(ForceCoef);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("stopradius: ");
	tokenizer.Put(StopRadius);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("radiusrate: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("minforceradius: ");
	tokenizer.Put(RadiusRate);
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("fadefactor: ");
	tokenizer.Put(FadeFactor);
	tokenizer.PutDelimiter("\n");
	if (HasDirection) {
		tokenizer.PutDelimiter("\n");
		tokenizer.PutDelimiter("direction:");
		tokenizer.Put(Direction);
		tokenizer.PutDelimiter("\n");
	}
	tokenizer.PutDelimiter("\n");
	tokenizer.PutDelimiter("forcetype:");
	tokenizer.Put(ForceType);
	tokenizer.PutDelimiter("\n");
	return true;
}

// 0x005A35A0
void phBoundForceField::Start(float radius)
{
	Active = true;
	Grow(radius, StopRadius, RadiusRate);
	TimeLeft = StopRadius / RadiusRate;
}

// 0x005A35D0
int phBoundForceField::FindIntersections(const phSegment *segment, phIntersection *in, phIntersection *out) const
{
	if (Active) {
		phSegment local;
		local.StartPos.Subtract(segment->StartPos, Position);
		local.EndPos.Subtract(segment->EndPos, Position);
		float radius2 = Radius * Radius;
		if (local.StartPos.Mag2() < radius2 && local.EndPos.Mag2() < radius2)
			return 0;
		Vector3 direction;
		direction.Subtract(local.EndPos, local.StartPos);
		float t1, t2;
		int count = SegmentToSphereIntersections(local.StartPos, direction, radius2, &t1, &t2);
		if (count) {
			Vector3 normal, position;
			normal.Scale(direction, t1);
			normal.Add(local.StartPos);
			if (in && segment->Flag != 3) {
				position.Lerp(t1, local.StartPos, local.EndPos);
				in->Set(position, normal, t1, 0.0f, 0, true, 0);
				if (count == 1 || !out)
					return 1;
				normal.Scale(direction, t2);
				normal.Add(local.StartPos);
				position.Lerp(t2, local.StartPos, local.EndPos);
				out->Set(position, normal, t2, 0.0f, 0, false, 0);
				return 2;
			}
			return 1;
		}
	}
	return 0;
}
