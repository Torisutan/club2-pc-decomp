// Functions of src/age/gfx/edgemodel.c that are not exact yet.
#define ATL_ARRAY_FILE "..\\atl/array.h"
#include "atl/array.h"
#include "vector/vector4.h"
#include <malloc.h>

static Vector4 NearPlane;								// 0x00858318, only written

// Same size and frame (0xB4), 26 lines left, 18 of them in one place: the order of two loads in the loop over offsets (the first difference),
// the operand order of x in the sum for the second far0, and of x in the sums of the caps. All are sums whose order the compiler chooses, in the
// exe differently from one statement to the next; writing the offset first changes some of them (that is why it stands first in some here).
// About 40 variants. What counted: Set(a + b) for the far corners, a loop variable for each loop, the vertices written out as arguments of the near cap.
// 0x005EC140
void gfxEdgePacket::DrawVolume(const gfxShadowLight *light, float distance, const Matrix34 *bones, unsigned int frontColor, unsigned int backColor,
	unsigned int frontCapColor, unsigned int backCapColor, bool drawNearCap, const Vector3 *vertices, const Vector3 *normals,
	bool drawCaps, bool drawFront, bool drawBack)
{
	gfxRenderState::SetWorld(gfxIdentity);
	const Matrix44 &camera = gfxRenderState::GetCamera();
	NearPlane.Set(camera.c.x, camera.c.y, camera.c.z,
		camera.d.x * camera.c.x + camera.d.y * camera.c.y + camera.d.z * camera.c.z - gfxPipeline::m_Viewport->GetNearClip() * 1.01f);

	Vector3 direction = light->Position;
	Vector3 *offsets = 0;
	Vector3 offset(0.0f, 0.0f, 0.0f);
	if (!light->Directional) {
		direction.Subtract(bones->d, light->Position);
		direction.Normalize();
		offsets = (Vector3 *)alloca(VertexCount * sizeof(Vector3));
		for (int i = 0; i < VertexCount; i++) {
			offsets[i].Subtract(vertices[i], light->Position);
			offsets[i].Normalize();
			offsets[i].Scale(distance);
		}
	}
	else
		offset = direction * distance;

	for (int i = 0; i < EdgeCount; i++) {
		const Edge &edge = Edges[i];
		const Vector3 *normal0 = &normals[edge.Triangle0];
		const Vector3 *normal1 = edge.Triangle1 >= 0 ? &normals[edge.Triangle1] : 0;
		const Vector3 *offset0, *offset1;
		if (!light->Directional) {
			offset0 = &offsets[edge.Vertex0];
			offset1 = &offsets[edge.Vertex1];
		}
		else {
			offset0 = &offset;
			offset1 = &offset;
		}
		float side = direction.Dot(*normal0);
		if (side > 0.0f && (!normal1 || direction.Dot(*normal1) <= 0.0f)) {
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0.Set(vertices[edge.Vertex0] + *offset0);
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1.Set(*offset1 + vertices[edge.Vertex1]);
			if (IsFrontFace(near0, far0, near1)) {
				if (drawFront) {
					AddSide(near0, far0, near1, frontColor);
					AddSide(near1, far0, far1, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near0, far0, near1, backColor);
				AddSide(near1, far0, far1, backColor);
			}
		}
		else if ((!normal1 || direction.Dot(*normal1) > 0.0f) && side <= 0.0f) {
			Vector3 near1 = vertices[edge.Vertex1];
			Vector3 far1;
			far1.Set(*offset1 + vertices[edge.Vertex1]);
			Vector3 near0 = vertices[edge.Vertex0];
			Vector3 far0;
			far0.Set(*offset0 + vertices[edge.Vertex0]);
			if (IsFrontFace(near1, far1, near0)) {
				if (drawFront) {
					AddSide(near1, far1, near0, frontColor);
					AddSide(near0, far1, far0, frontColor);
				}
			}
			else if (drawBack) {
				AddSide(near1, far1, near0, backColor);
				AddSide(near0, far1, far0, backColor);
			}
		}
	}

	if (drawCaps) {
		for (int i = 0; i < TriangleCount; i++) {
			const Triangle &triangle = Triangles[i];
			if (triangle.Unique && direction.Dot(normals[i]) > 0.0f) {
				Vector3 far0, far1, far2;
				if (!light->Directional) {
					far0.Set(vertices[triangle.Vertex0] + offsets[triangle.Vertex0]);
					far1.Set(offsets[triangle.Vertex1] + vertices[triangle.Vertex1]);
					far2.Set(vertices[triangle.Vertex2] + offsets[triangle.Vertex2]);
				}
				else {
					far0.Set(vertices[triangle.Vertex0] + offset);
					far1.Set(vertices[triangle.Vertex1] + offset);
					far2.Set(vertices[triangle.Vertex2] + offset);
				}
				if (IsFrontFace(far2, far1, far0)) {
					if (drawFront)
						AddSide(far2, far1, far0, frontCapColor);
				}
				else if (drawBack)
					AddSide(far2, far1, far0, backCapColor);
				if (drawNearCap) {
					if (IsFrontFace(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2])) {
						if (drawFront)
							AddSide(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2], frontCapColor);
					}
					else if (drawBack)
						AddSide(vertices[triangle.Vertex0], vertices[triangle.Vertex1], vertices[triangle.Vertex2], backCapColor);
				}
			}
		}
	}
	Flush();
	gfxRenderState::SetClipping(true);
}

// 6 lines left, same size and frame: the order of base and index in the copy loop of the second Grow of triangleMap (first difference), and the order of two
// reloads after the growth of packetTriangles, in two places (edges before the count in retail). About 23 variants: Append(value), one method with a
// default step, order of the locals and of the flags, loop variables. Goes after gfxEdgePacket::operator=. Needs the includes
// and ATL_ARRAY_FILE of this draft there; it also needs atArray::Grow(int step):
//   T &Grow(int step) { if (Count == Size) Resize(Size + step); return Data[Count++]; }
// It is not in atl/array.h because its declaration alone changes Resize of mcPreRaceCamAnim (0x00497660).
// Makes a packet of what was collected and empties the lists.
// In place of the method, so that the draft compiles.
template <class T> inline T &Grow(atArray<T> &array, int step)
{
	if (array.GetCount() == array.GetSize())
		array.Resize(array.GetSize() + step);
	return array.Append();
}

#define FINISH_PACKET() { \
	gfxEdgePacket &packet = packets[PacketCount++]; \
	int k; \
	packet.Vertices = NEW gfxEdgePacket::Vertex[packetVertices.GetCount()]; \
	packet.VertexCount = packetVertices.GetCount(); \
	for (k = 0; k < packetVertices.GetCount(); k++) \
		packet.Vertices[k] = vertices[packetVertices[k]]; \
	packet.Triangles = NEW gfxEdgePacket::Triangle[packetTriangles.GetCount()]; \
	packet.TriangleCount = packetTriangles.GetCount(); \
	for (k = 0; k < packetTriangles.GetCount(); k++) { \
		packet.Triangles[k].Vertex0 = vertexMap[triangles[packetTriangles[k]].Vertex0]; \
		packet.Triangles[k].Vertex1 = vertexMap[triangles[packetTriangles[k]].Vertex1]; \
		packet.Triangles[k].Vertex2 = vertexMap[triangles[packetTriangles[k]].Vertex2]; \
		packet.Triangles[k].Unique = triangles[packetTriangles[k]].Unique; \
		triangles[packetTriangles[k]].Unique = 0; \
	} \
	packet.Edges = NEW gfxEdgePacket::Edge[packetEdges.GetCount()]; \
	packet.EdgeCount = packetEdges.GetCount(); \
	for (k = 0; k < packetEdges.GetCount(); k++) { \
		packet.Edges[k].Vertex0 = vertexMap[edges[packetEdges[k]].Vertex0]; \
		packet.Edges[k].Vertex1 = vertexMap[edges[packetEdges[k]].Vertex1]; \
		packet.Edges[k].Triangle0 = triangleMap[edges[packetEdges[k]].Triangle0]; \
		if (edges[packetEdges[k]].Triangle1 < 0) \
			packet.Edges[k].Triangle1 = -1; \
		else \
			packet.Edges[k].Triangle1 = triangleMap[edges[packetEdges[k]].Triangle1]; \
	} \
	packetVertices.Clear(); \
	packetTriangles.Clear(); \
	packetEdges.Clear(); \
}

// 0x005EAD10
void gfxEdgeModel::Read(datBaseTokenizer &t)
{
	int vertexCount = t.MatchInt("verts:");
	int triangleCount = t.MatchInt("tris:");
	int edgeCount = t.MatchInt("edges:");
	Optimized = t.MatchInt("optimized:") != 0;

	int i;
	atArray<gfxEdgePacket::Vertex> vertices;
	for (i = 0; i < vertexCount; i++) {
		vertices.Append();
		gfxEdgePacket::Vertex &vertex = vertices[i];
		t.MatchVector("v", vertex.Position);
		vertex.Bone = t.GetInt();
	}
	atArray<gfxEdgePacket::Triangle> triangles;
	for (i = 0; i < triangleCount; i++) {
		triangles.Append();
		triangles[i].Vertex0 = t.MatchInt("tri");
		triangles[i].Vertex1 = t.GetInt();
		triangles[i].Vertex2 = t.GetInt();
		triangles[i].Unique = 1;
	}
	atArray<gfxEdgePacket::Edge> edges;
	for (i = 0; i < edgeCount; i++) {
		edges.Append();
		t.GetDelimiter("e");
		edges[i].Vertex0 = t.GetInt();
		edges[i].Vertex1 = t.GetInt();
		edges[i].Triangle0 = t.GetInt();
		edges[i].Triangle1 = t.GetInt();
	}

	// Each packet gets as many edges as fit, with the triangles at both sides and their vertices.
	gfxEdgePacket packets[256];
	PacketCount = 0;
	atArray<int> packetVertices, packetTriangles, packetEdges;
	atArray<short> vertexMap, triangleMap;	// where a vertex or triangle of the model is in the packet
	int j;
	vertexMap.Clear();
	for (j = 0; j < vertexCount; j++)
		Grow(vertexMap, 256) = -1;
	triangleMap.Clear();
	for (j = 0; j < triangleCount; j++)
		Grow(triangleMap, 256) = -1;
	for (i = 0; i < edgeCount; i++) {
		bool newTriangle0 = true;
		bool newTriangle1 = true;
		for (j = 0; j < packetTriangles.GetCount(); j++) {
			if (packetTriangles[j] == edges[i].Triangle0) {
				newTriangle0 = false;
				if (!newTriangle1)
					break;
			}
			if (edges[i].Triangle1 < 0 || packetTriangles[j] == edges[i].Triangle1) {
				newTriangle1 = false;
				if (!newTriangle0)
					break;
			}
		}
		bool newVertex00 = false, newVertex01 = false, newVertex02 = false;
		bool newVertex10 = false, newVertex11 = false, newVertex12 = false;
		if (newTriangle0) {
			newVertex00 = newVertex01 = newVertex02 = true;
			for (j = 0; j < packetVertices.GetCount(); j++) {
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex0)
					newVertex00 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex1)
					newVertex01 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle0].Vertex2)
					newVertex02 = false;
			}
		}
		if (newTriangle1) {
			newVertex10 = newVertex11 = newVertex12 = true;
			for (j = 0; j < packetVertices.GetCount(); j++) {
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex0)
					newVertex10 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex1)
					newVertex11 = false;
				if (packetVertices[j] == triangles[edges[i].Triangle1].Vertex2)
					newVertex12 = false;
			}
		}

		if (packetEdges.GetCount() == gfxEdgePacket::MaxVertices - 4
			|| packetTriangles.GetCount() + newTriangle0 + newTriangle1 > gfxEdgePacket::MaxVertices - 4
			|| packetVertices.GetCount() + newVertex00 + newVertex01 + newVertex02 + newVertex10 + newVertex11 + newVertex12
				> gfxEdgePacket::MaxVertices - 4) {
#line 283
			FINISH_PACKET()
			vertexMap.Clear();
			for (j = 0; j < vertexCount; j++)
				Grow(vertexMap, 256) = -1;
			triangleMap.Clear();
			for (j = 0; j < triangleCount; j++)
				Grow(triangleMap, 256) = -1;
			newVertex00 = newVertex01 = newVertex02 = newVertex10 = newVertex11 = newVertex12 = newTriangle0 = newTriangle1 = true;
		}

		packetEdges.Append() = i;
		if (newTriangle0) {
			triangleMap[edges[i].Triangle0] = packetTriangles.GetCount();
			packetTriangles.Append() = edges[i].Triangle0;
		}
		if (newTriangle1) {
			triangleMap[edges[i].Triangle1] = packetTriangles.GetCount();
			packetTriangles.Append() = edges[i].Triangle1;
		}
		if (newVertex00) {
			vertexMap[triangles[edges[i].Triangle0].Vertex0] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex0;
		}
		if (newVertex01) {
			vertexMap[triangles[edges[i].Triangle0].Vertex1] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex1;
		}
		if (newVertex02) {
			vertexMap[triangles[edges[i].Triangle0].Vertex2] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle0].Vertex2;
		}
		if (newVertex10) {
			vertexMap[triangles[edges[i].Triangle1].Vertex0] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex0;
		}
		if (newVertex11) {
			vertexMap[triangles[edges[i].Triangle1].Vertex1] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex1;
		}
		if (newVertex12) {
			vertexMap[triangles[edges[i].Triangle1].Vertex2] = packetVertices.GetCount();
			packetVertices.Append() = triangles[edges[i].Triangle1].Vertex2;
		}
	}
	if (packetEdges.GetCount()) {
#line 328
		FINISH_PACKET()
	}
#line 332
	Packets = NEW gfxEdgePacket[PacketCount];
	for (i = 0; i < PacketCount; i++)
		Packets[i] = packets[i];
	if (PacketCount > 1)
		Warningf("Edgemodel packet count > 1, can cause shadow volume artifacts!  May need to increase packet size");
}
