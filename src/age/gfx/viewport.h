// Name: gfxViewport in the Midtown Madness 2 linker map. Transform is ours.
#ifndef GFX_VIEWPORT_H
#define GFX_VIEWPORT_H

class Vector4;

class gfxViewport {
public:
	// Our name.
	struct Window {
		int X, Y, Width, Height;
		float Near, Far;                             // the range in the depth buffer
	};

	~gfxViewport();

	int Release()                                        // our name
	{
		if (--RefCount)
			return RefCount;
		delete this;
		return 0;
	}

	// 0x00419DE0. An orthographic view whose units are the pixels of the window. Our name.
	void SetScreenOrtho();

	// 0x005FA8B0. aspect 0 keeps the usual one. Name from the linker map.
	void Perspective(float fov, float aspect, float nearClip, float farClip);
	// 0x005FA500. From the world to the screen. w becomes the reciprocal of the distance.
	void Transform(Vector4 &out, const Vector4 &in);

	// 0x005FA550. 0 if the sphere is out of view. distance is optional. Name from the linker map.
	int SphereVisible(float x, float y, float z, float radius, float *distance);

	// 0x005FAAB0. Name from the linker map.
	void SetWindow(int x, int y, int width, int height, float nearDepth, float farDepth);

	int RefCount;                                        // +0x000
	char Unknown004[0x160];
	Window CurrentWindow;                                // +0x164, our name
};

#endif
