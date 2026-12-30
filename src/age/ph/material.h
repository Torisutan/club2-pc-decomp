#ifndef PH_MATERIAL_H
#define PH_MATERIAL_H

// lvlMaterial is from OpenMM2, code/midtown2/lvl/lvlmaterial.h (GPL-3.0), whose Drag, Width, Height and Depth are in the same order.
class phMaterial {
public:
	virtual ~phMaterial();

	float GetFriction() const { return Friction; }

	int Type;
	char Unknown08[0x24];
	float Friction;
	float Elasticity;
};

class lvlMaterial : public phMaterial {
public:
	enum { TYPE = 2 };

	float GetDrag() const { return Drag; }
	float GetWidth() const { return Width; }
	float GetHeight() const { return Height; }
	float GetDepth() const { return Depth; }

	float Drag;
	float Width;
	float Height;
	float Depth;
};

#endif
