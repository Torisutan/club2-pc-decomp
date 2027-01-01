#include "fx/ptx.h"
#include "fx/birth.h"
#include "core/new.h"
#include "core/output.h"
#include "data/timemgr.h"
#include "gfx/color.h"
#include "gfx/pipeline.h"
#include "gfx/rstate.h"
#include "gfx/texture.h"
#include "gfx/vgl.h"
#include "gfx/viewport.h"
#include "vector/matrix34.h"

const fxMeshCardVertex fxMeshCard::Quad[MaxVertices] = {
	{ -0.5f, -0.5f, 0.0f, 0.0f },
	{ 0.5f, -0.5f, 1.0f, 0.0f },
	{ 0.5f, 0.5f, 1.0f, 1.0f },
	{ -0.5f, 0.5f, 0.0f, 1.0f },
};
Vector2 fxMeshCard::QuadPositions[QuadRotations * MaxVertices];

float fxParticles::FarDistance;
float fxParticles::FarDetail;
float fxParticles::NearDistance;
int fxParticles::CameraCount;
float fxParticles::NearDetail;
Vector3 fxParticles::Cameras[MaxCameras];

fxParticlesMgr *fxParticlesMgr::Instance;

// 0x005776B0
void fxParticles::Reset()
{
	SparkCount = 0;
	Matrix = 0;
	Time = 0.0f;
	VisibleFrames = 30;
}

// 0x005776D0
float fxParticles::GetDetail(const Vector3 &position)
{
	if (FarDetail == NearDetail)
		return NearDetail;

	float nearest = 1e13f;
	for (int i = 0; i < CameraCount; i++) {
		float distance = position.Dist2(Cameras[i]);
		if (distance < nearest)
			nearest = distance;
	}

	float t = (sqrtf(nearest) - NearDistance) / (FarDistance - NearDistance);
	if (t < 0.0f)
		t = 0.0f;
	else if (t > 1.0f)
		t = 1.0f;
	return t * (FarDetail - NearDetail) + NearDetail;
}

// 0x00577A00
void fxMeshCard::Init(int vertexCount, const fxMeshCardVertex *vertices, int rotations, int columns, int rows)
{
	VertexCount = vertexCount;
	Rotations = rotations;
	if (!vertices)
		vertices = Quad;
	if (vertices == Quad && rotations == QuadRotations)
		Positions = QuadPositions;
	else
#line 508
		Positions = NEW Vector2[rotations * MaxVertices];

	float angle = 0.0f;
	float step = 2.0f * PI / rotations;
	Vector2 *position = Positions;
	for (; rotations; rotations--) {
		float c = cosf(angle);
		float s = sinf(angle);
		for (int i = 0; i < vertexCount; i++) {
			position[i].x = c * vertices[i].x - s * vertices[i].y;
			position[i].y = s * vertices[i].x + c * vertices[i].y;
		}
		angle += step;
		position += MaxVertices;
	}

#line 532
	TexCoords = NEW Vector2[columns * rows * MaxVertices];
	Vector2 *texCoord = TexCoords;
	float width = 1.0f / columns;
	float height = 1.0f / rows;
	for (int row = 0; row < rows; row++) {
		for (int column = 0; column < columns; column++, texCoord += MaxVertices) {
			for (int i = 0; i < vertexCount; i++) {
				texCoord[i].x = (column + vertices[i].s) * width;
				texCoord[i].y = (row + vertices[i].t) * height;
			}
		}
	}
}

// 0x00577C80
fxMeshCard::fxMeshCard()
{
	TexCoords = 0;
}

// 0x00577C90
fxMeshCard::~fxMeshCard()
{
	if (TexCoords)
		delete TexCoords;
}

// 0x00577CA0
void fxMeshCard::Draw(const asSparkPos *sparks, int count)
{
	while (count--) {
		int frame = sparks->TexFrame;
		int rotation = sparks->Rotation;
		float radius = sparks->Radius;
		const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
		const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
		const Matrix44 &camera = gfxRenderState::GetCamera();
		vglColor(sparks->Color);
		vglBegin(gfxTriangleFan, VertexCount);
		for (int i = 0; i < VertexCount; i++) {
			vglTexCoord2f(texCoord->x, texCoord->y);
			float x = radius * position->x;
			float y = radius * position->y;
			vglVertex3f(x * camera.a.x + y * camera.b.x + sparks->Position.x,
				x * camera.a.y + y * camera.b.y + sparks->Position.y,
				x * camera.a.z + y * camera.b.z + sparks->Position.z);
			texCoord++;
			position++;
		}
		vglEnd();
		sparks++;
	}
}

// 0x00577DD0
void fxMeshCard::DrawShadows(const asSparkPos *sparks, int count)
{
	while (count--) {
		if (sparks->Flags & asBirthRule::FLAG_SHADOW && sparks->Position.y - sparks->Height > 0.01f) {
			int frame = sparks->TexFrame;
			int rotation = sparks->Rotation;
			float radius = sparks->Radius;
			const Vector2 *position = &Positions[(rotation & (Rotations - 1)) * MaxVertices];
			const Vector2 *texCoord = &TexCoords[frame * MaxVertices];
			// Byte 0 is passed as red. By the comment in the header it is blue: one of the two is wrong.
			vglColor(PackColor((sparks->Color & 0xff) >> 1, sparks->Colors[1] >> 1, sparks->Colors[2] >> 1, sparks->Colors[3]));
			vglBegin(gfxTriangleFan, VertexCount);
			for (int i = 0; i < VertexCount; i++) {
				vglTexCoord2f(texCoord->x, texCoord->y);
				float x = radius * position->x;
				float y = radius * position->y;
				vglVertex3f(x + y * 0.0f + sparks->Position.x, x * 0.0f + y * 0.0f + sparks->Height, sparks->Position.z + (x * 0.0f + y));
				texCoord++;
				position++;
			}
			vglEnd();
		}
		sparks++;
	}
}

// 0x00577F30
fxParticlesMgr::fxParticlesMgr(int size)
{
#line 704
	List = NEW fxParticles *[size];
	Size = size;
	Count = 0;
	Instance = this;
}

// 0x00577F70
fxParticlesMgr::~fxParticlesMgr()
{
	delete List;
	Instance = 0;
}

void fxParticlesMgr::Add(fxParticles *particles)
{
	List[Count++] = particles;
}

// 0x00577F90
void fxParticlesMgr::Remove(fxParticles *particles)
{
	bool found = false;
	for (int i = 0; i < Count; i++) {
		if (found)
			List[i - 1] = List[i];
		if (List[i] == particles)
			found = true;
	}
	if (found && Count > 0)
		Count--;
}

// 0x00577FE0
void fxParticlesMgr::Cull(int drawMask)
{
	gfxRenderState::SetZWriteEnable(false);
	for (int i = 0; i < Count; i++)
		if (List[i]->DrawMask & drawMask)
			List[i]->Cull();
	gfxRenderState::SetZWriteEnable(true);
}

// 0x00578030
void fxParticlesMgr::Update()
{
	for (int i = 0; i < Count; i++)
		List[i]->Update();
}

// 0x00578060
fxParticles::fxParticles()
{
	MaxSparks = 0;
	Sparks = 0;
	Positions = 0;
	Texture = 0;
	Unknown54 = 0;
	SpewCount = 0.0f;
	BirthRule = 0;
	Wind.Zero();
	Unknown6C = 0;
	Unknown70 = -9.8f;
	Intensity = 1.0f;
	Lighting = true;
	DrawMask = -1;
	CullCenter.Zero();
	CullRadius = 0.0f;
	BlendSet = 0;
	Reset();
	if (fxParticlesMgr::GetInstance())
		fxParticlesMgr::GetInstance()->Add(this);
	NearDistance = 50.0f;
	FarDistance = 1000.0f;
	NearDetail = 1.0f;
	FarDetail = 1.0f;
	CameraCount = 0;
}

// 0x00578110
fxParticles::~fxParticles()
{
	if (Sparks)
		delete Sparks;
	if (Positions)
		delete Positions;
	if (Texture)
		Texture->Release();
	if (fxParticlesMgr::GetInstance())
		fxParticlesMgr::GetInstance()->Remove(this);
}

// 0x00578180
void fxParticles::Init(int count, int columns, int rows, int vertexCount, const fxMeshCardVertex *vertices)
{
#line 121
	Sparks = NEW asSparkInfo[count];
	Positions = NEW asSparkPos[count];
	MaxSparks = count >> (useSoftware << 1);
	MeshCard.Init(vertexCount, vertices, 256, columns, rows);
}

// 0x005781F0
void fxParticles::SetTexture(gfxTexture *texture, bool addRef)
{
	if (Texture)
		Texture->Release();
	Texture = texture;
	if (texture && addRef)
		texture->AddRef();
}

// 0x00578580
void fxParticles::Cull()
{
	bool lighting = false;
	if (!Lighting) {
		lighting = gfxRenderState::GetLighting();
		gfxRenderState::SetLighting(false);
	}

	if (CullRadius > 0.0001f && !gfxPipeline::m_Viewport->IsSphereVisible(CullCenter.x, CullCenter.y, CullCenter.z, CullRadius, 0))
		return;

	VisibleFrames = 30;
	if (SparkCount > 0) {
		if (!Texture) {
			Errorf("fxParticles::Cull: Null texture");
			return;
		}
		gfxBlendSet blendSet = gfxRenderState::GetBlendSet();
		gfxRenderState::SetBlendSet((gfxBlendSet)BlendSet, 128);
		vglBindTexture(Texture);
		MeshCard.DrawShadows(Positions, SparkCount);
		MeshCard.Draw(Positions, SparkCount);
		vglColor(0xFFFFFFFF);
		gfxRenderState::SetBlendSet(blendSet, 128);
		if (!Lighting)
			gfxRenderState::SetLighting(lighting);
	}
}
