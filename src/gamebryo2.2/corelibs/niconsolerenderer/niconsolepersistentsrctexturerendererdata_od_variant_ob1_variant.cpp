// produce (ebp frame in an /O2 unit). Move the functions to their real unit once identified.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/BSMultiBound.h"
#include "../../../../include/BSMultiBoundShape.h"
#include "../../../../include/NiStream.h"

// @fnv 0x00c35fe0
// src: XBOX_PDB 0x00c35fe0
// pdb: BSMultiBound::CopyMembers | BSMultiBound.obj | debug, call graph, medium
// pdb params: pDest, arCloneData
// pdb locals: pshape
void BSMultiBound::CopyMembers_00c35fe0(BSMultiBound* pkDest, CloningProcess& kCloning)
{
    NiObject::CopyMemberData(pkDest, kCloning);
    pkDest->spShape = static_cast<BSMultiBoundShape*>(spShape->MakeClone(kCloning));
}

// @fnv 0x00c360a0
// pdb: BSMultiBound::RegisterStreamables | BSMultiBound.obj | retail, upstream name already matches, high
// pdb params: arStream
bool BSMultiBound::RegisterStreamables(NiStream& arStream)
{
    if (!NiObject::RegisterStreamables(arStream))
        return false;
    spShape->RegisterStreamables(arStream);
    return true;
}

// @fnv 0x00c36240
// src: XBOX_PDB 0x00c36240
// pdb: BSMultiBound::QPointWithin | BSMultiBound.obj | debug, upstream name already matches, high
// pdb params: aPoint
unsigned char BSMultiBound::QPointWithin(int aPoint)
{
    if (spShape)
        return spShape->BSMultiBoundSphere_QPointWithin((NiPoint3*)aPoint);
    return 0;
}
