// Two functions of src/age/fx/billboard.c: paste them there (the table of tiles is in that file), 0x0057BCA0 before fxBeginBillboards
// and 0x0057BF60 before fxEndBillboards, with gfx/rstate.h and vector/matrix34.h.
#include "fx/billboard.h"
#include "gfx/rstate.h"
#include "gfx/vgl.h"
#include "vector/matrix34.h"

// A part of a texture. Our name.
struct fxTile {
	float Left, Top, Right, Bottom;
};

static fxTile *CurrentTiles;

// The axes of the camera.
static Vector4 CameraForward;
static Vector3 CameraUp;

// CameraRight and CameraUp, turned around CameraForward by one of 128 angles.
struct fxTurnedAxes {
	Vector3 Right;
	Vector3 Up;
};
enum { TurnCount = 128 };
static fxTurnedAxes TurnedAxes[TurnCount];
static Vector3 CameraRight;

// Same size and instructions: only the order of two factors in the y and z of the turned CameraUp differs (10 variants: Dot3x3, Transform3x3,
// the order of the static variables). The compiler takes the products of CameraForward out of the loop.
// Round 7 (3 variants): Without static for the variables, or with Transform3x3, 70 lines.
// Round 8: TransformVector/TransformPoint (vector/transformpoint.h) changes nothing.
// Round 9: Transform3x3 in place of Dot3x3 leaves 8 lines, Up before Right 18.
// 0x0057BCA0
void FUN_0057bca0()
{
	const Matrix44 &camera = gfxRenderState::GetCamera();
	CameraRight.Set(camera.a.x, camera.a.y, camera.a.z);
	CameraUp.Set(camera.b.x, camera.b.y, camera.b.z);
	CameraForward.Set(camera.c);

	for (int i = 0; i < TurnCount; i++) {
		float angle = i / (float)TurnCount;
		angle *= 2.0f * PI;
		float c = cosf(angle);
		float s = sinf(angle);
		float t = 1.0f - c;
		Matrix34 turn;
		turn.a.x = CameraForward.x * CameraForward.x * t + c;
		turn.b.y = CameraForward.y * CameraForward.y * t + c;
		turn.c.z = CameraForward.z * CameraForward.z * t + c;
		turn.a.y = CameraForward.x * CameraForward.y * t + CameraForward.z * s;
		turn.b.x = CameraForward.x * CameraForward.y * t - CameraForward.z * s;
		turn.a.z = CameraForward.x * CameraForward.z * t - CameraForward.y * s;
		turn.c.x = CameraForward.x * CameraForward.z * t + CameraForward.y * s;
		turn.b.z = CameraForward.y * CameraForward.z * t + CameraForward.x * s;
		turn.c.y = CameraForward.y * CameraForward.z * t - CameraForward.x * s;
		TurnedAxes[i].Right.Dot3x3(CameraRight, turn);
		TurnedAxes[i].Up.Dot3x3(CameraUp, turn);
	}
}

// A vertex with its own color and texture coordinates.
static inline void Vertex(float x, float y, float z, unsigned int color, const float &s, const float &t)
{
	vglBufferVertex *vertex = vglCurrentVertex;
	vertex->x = x;
	vertex->y = y;
	vertex->z = z;
	vertex->Color = color;
	vertex->s = s;
	vertex->t = t;
	vglCurrentVertex++;
}

// All instructions agree, but the load of x - rightX and the addition of upX for the last corner stand two and three instructions later than
// in retail (9 variants: vectors, corners as arguments or written out, the order of the parameters, more names).
// Round 7 (2 variants): Without static for the variables no change.
// 0x0057BF60
void FUN_0057bf60(int tile, float angle, float x, float y, float z, float width, float height, unsigned int color)
{
	const fxTile &part = CurrentTiles[tile];
	float rightX, rightY, rightZ, upX, upY, upZ;
	if (angle != 0.0f) {
		angle *= 1.0f / (2.0f * PI);
		angle = angle * TurnCount + 12582912.0f;
		int turn = *(int *)&angle & (TurnCount - 1);
		while (turn < 0)
			turn = TurnCount - turn;
		rightX = TurnedAxes[turn].Right.x * width;
		rightY = TurnedAxes[turn].Right.y * width;
		rightZ = TurnedAxes[turn].Right.z * width;
		upX = TurnedAxes[turn].Up.x * height;
		upY = TurnedAxes[turn].Up.y * height;
		upZ = TurnedAxes[turn].Up.z * height;
	} else {
		rightX = CameraRight.x * width;
		rightY = CameraRight.y * width;
		rightZ = CameraRight.z * width;
		upX = CameraUp.x * height;
		upY = CameraUp.y * height;
		upZ = CameraUp.z * height;
	}

	float x0 = x - rightX - upX;
	float y0 = y - rightY - upY;
	float z0 = z - rightZ - upZ;
	float x1 = x + rightX + upX;
	float y1 = y + rightY + upY;
	float z1 = z + rightZ + upZ;
	Vertex(x0, y0, z0, color, part.Left, part.Top);
	Vertex(x + rightX - upX, y + rightY - upY, z + rightZ - upZ, color, part.Right, part.Top);
	Vertex(x1, y1, z1, color, part.Right, part.Bottom);
	Vertex(x0, y0, z0, color, part.Left, part.Top);
	Vertex(x1, y1, z1, color, part.Right, part.Bottom);
	Vertex(x - rightX + upX, y - rightY + upY, z - rightZ + upZ, color, part.Left, part.Bottom);
}

