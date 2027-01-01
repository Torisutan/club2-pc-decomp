// Goes into src/age/cranimation/ragdolltype.c after crRagdollBones::Init.
// 195 instructions, all the same but two: in the third sum of UnTransform retail multiplies y by the value in memory and x by that on the x87
// stack, ours adds z and x in the other order (x + z + y in retail, z + y + x here). 10 variants: UnTransform in place and with two arguments,
// DotTranspose, Subtract and Dot3x3Transpose, the offset before the branch, struct copy.
#include "cranimation/ragdolltype.h"
#include "cranimation/skeleton.h"

// Round 7 (10 variants): Mechanical changes (order of locals, terms and statements) bring nothing.
// Round 8: TransformVector/TransformPoint (vector/transformpoint.h) changes nothing.
// 0x0057EE00
void crRagdollType::FUN_0057ee00(const crSkeleton &skeleton)
{
	phBoundComposite *bound = GetBound();
	int count = bound->NumBounds;
	for (int i = 0; i < count; i++) {
		int link = Body.BoundLinks[i];
		if (link < 0)
			continue;
		crRagdollPart &part = Parts[link];
		for (int j = 0; j < part.Bones.Count; j++)
			part.Bones.Matrices[j].Set(skeleton.Bones[part.Bones.Bones[j]].Local);
		part.Matrix.Dot3x3Transpose(bound->FirstMatrices[i], skeleton.Globals[part.Bone]);
		part.Matrix.d.Zero();
		Matrix34 matrix;
		matrix.Dot(part.Matrix, skeleton.Globals[part.Bone]);
		bound->FirstMatrices[i].Set(matrix);

		phLink *link2 = Body.Links[link];
		if (link2->Parent) {
			Matrix34 parent;
			link2->Parent->GetMatrix(parent);
			Vector3 offset;
			parent.UnTransform(matrix.d, offset);
			link2->Offset.Set(offset);
		}
		else
			link2->Offset.Set(matrix.d);
	}
}
