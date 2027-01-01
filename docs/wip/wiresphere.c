// Functions of src/age/gfx/wiresphere.c that are not exact yet.

// 2 lines differ: retail multiplies sinf(turn) by radius.z first, then by sine. Swapping the two in the source changes nothing. 13
// variants; a local for sinf(turn) * radius.z is worse (8 lines).
// 0x005FBD90
void DrawWireEllipsoid(const Vector3 &radius, const Matrix34 &matrix, int segments, bool bothWays)
{
	if (segments < 4)
		segments = 4;
	gfxRenderState::SetWorld(matrix);
	float sine;
	int i, j;
	for (i = 1; i < segments >> 1; i++) {
		float angle = i * PI / (segments >> 1);
		float y = cosf(angle) * radius.y;
		sine = sinf(angle);
		vglBegin(gfxLineStrip, segments + 1);
		for (j = 0; j <= segments; j++) {
			float turn = j * (2.0f * PI) / segments;
			vgl_VERTEX_VCT1(cosf(turn) * radius.x * sine, y, sinf(turn) * sine * radius.z);
		}
		vglEnd();
	}
	if (bothWays) {
		for (i = 0; i < segments >> 1; i++) {
			float angle = i * PI / (segments >> 1);
			float x = cosf(angle) * radius.x;
			float z = sinf(angle) * radius.x;
			vglBegin(gfxLineStrip, segments + 1);
			for (j = 0; j <= segments; j++) {
				float turn = j * (2.0f * PI) / segments;
				sine = sinf(turn);
				vgl_VERTEX_VCT1(x * sine, cosf(turn) * radius.y, z * sine);
			}
			vglEnd();
		}
	}
}
