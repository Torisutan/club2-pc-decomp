// The file name and all names are ours. Only what other files use is declared.
#ifndef GFX_CUBEMAP_H
#define GFX_CUBEMAP_H

#include "vector/matrix44.h"

// The world around a point, drawn into the six sides of a cube, for what a car reflects.
class gfxCubeMap {
public:
	gfxCubeMap();                                        // 0x005E95D0
	~gfxCubeMap();                                       // 0x005E9DB0

	void Init(int size, float nearClip, float farClip);  // 0x005E9E80
	// Draws the sides one after another.
	void Begin();                                        // 0x005E9600
	void BeginSide(Matrix44 camera, int side);           // 0x005E9990
	void End();                                          // 0x005E9670
	// Uses it as the texture of a stage.
	void SetTexture(int stage);                          // 0x005E9A10

	// The state of the device for models that reflect it, without shaders if there is no hardware for them.
	static bool BeginReflection(bool useShaders);        // 0x005E9FB0
	static void EndReflection();                         // 0x005E9AD0

private:
	char Unknown00[0x84];
};

#endif
