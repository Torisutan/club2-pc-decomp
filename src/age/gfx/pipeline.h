// Names: gfxPipeline in the Midtown Madness 2 linker map, except the ones marked as ours.
#ifndef GFX_PIPELINE_H
#define GFX_PIPELINE_H

class gfxBitmap;
class gfxImage;
class gfxViewport;

class gfxPipeline {
public:
	enum { CLEAR_COLOR = 1, CLEAR_Z = 2, CLEAR_ALL = 3 };		// our names
	enum { FLAG_QUIT = 1, FLAG_INACTIVE = 2, FLAG_KEEP_RUNNING = 0x10 };	// our names

	static void SetRes(int width, int height, int depth, int zDepth, bool unknown);
	static bool BeginGfx();
	static void EndGfx();
	static bool Begin();					// our name, from the message of End
	static void End();
	static void SetTitle(const char *title);
	static void SafeBeginGfx();
	static void BeginFrame();
	static void EndFrame();
	static void Clear(unsigned int flags, unsigned int color, float z, unsigned int stencil);
	static void Manage();
	static void ClearRect(int x, int y, int width, int height, unsigned int color, unsigned int stencil);	// our name
	static void CopyBitmap(int x, int y, gfxBitmap *bitmap);
	static gfxViewport *CreateViewport();
	static void SetViewport(gfxViewport *viewport);

	static void SetFrameInterval(int interval)		// our name
	{
		if (FrameInterval != interval)
			FrameInterval = interval;
	}

	static int m_iWidth;
	static int m_iHeight;
	static int RefreshRate;                              // our name
	static int FrameInterval;                            // our name, screen refreshes per frame
	static unsigned int Flags;                           // our name
	static unsigned int ClearColor;                      // our name
	static gfxViewport *VP;
	static gfxViewport *m_Viewport;
	static bool Unknown0085AE84;
};

// True if there is no hardware for transform and lighting. Name from fireboyd78.
extern bool useSoftware;

// The number of the icon of the window. Name from fireboyd78.
extern int iconId;

// EndFrame calls gfxFrameCallbacks. Our name.
extern bool gfxCallFrameCallbacks;

#endif
