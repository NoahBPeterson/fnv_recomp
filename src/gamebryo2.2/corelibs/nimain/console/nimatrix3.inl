
#include "nimatrix3_decls.h"

// @fnv 0x004D9AE0
// pdb: NiMatrix3::operator== | RagDollData.obj | debug, call graph, medium
// pdb params: mat
bool NiMatrix3::operator==(const NiMatrix3& matrix) const
{
    return m_pEntry[0][0] == matrix.m_pEntry[0][0]
        && m_pEntry[0][1] == matrix.m_pEntry[0][1]
        && m_pEntry[0][2] == matrix.m_pEntry[0][2]
        && m_pEntry[1][0] == matrix.m_pEntry[1][0]
        && m_pEntry[1][1] == matrix.m_pEntry[1][1]
        && m_pEntry[1][2] == matrix.m_pEntry[1][2]
        && m_pEntry[2][0] == matrix.m_pEntry[2][0]
        && m_pEntry[2][1] == matrix.m_pEntry[2][1]
        && m_pEntry[2][2] == matrix.m_pEntry[2][2];
}

#pragma optimize("gty", on)
// @fnv 0x00A69970
// pdb: NiPlane::NiPlane | NiPlane.obj | debug, object-file gap fill, low
// pdb params: kNormal, fConstant
NiPlane::NiPlane(const NiPoint3& n,float constant) { *reinterpret_cast<NiPoint3*>(&m_kNormal) = n; m_fConstant = constant; }

#pragma optimize("", off)

// @fnv 0x006404B0
// pdb: NiAVObject::SetRotate | Stars.obj | debug, call graph, high
// pdb params: fAngle, x, y, z
void NiAVObject::SetLocalRotation(float fAngle,float x,float y,float z) { m_kLocal.m_Rotate.MakeRotation(fAngle,x,y,z); }

// @fnv 0x0045BBA0
// pdb: NiCamera::GetWorldDirection | TES.obj | debug, call graph (shared callers), medium
// pdb locals: kDVector
NiPoint3 NiAVObject::GetWorldTranslation() {
 NiPoint3 result;

 m_kWorld.m_Rotate.GetCol(0,result);
 return result;
}

// @fnv 0x004168A0
// pdb: NiMatrix3::MakeRotation | ExtraDataList.obj | retail, upstream name already matches, high
// pdb params: fAngle, x, y, z
// pdb locals: omcs, xym, ysin, xzm, zsin, z2, yzm, xsin, cs, sn, x2, y2
void NiMatrix3::MakeRotation(float fAngle,float x,float y,float z) {
 struct {float omc,xy,ys,xz,zs,z2,yz,xs,c,s,x2,y2;} v;
 NiSinCos_004169a0(fAngle,v.s,v.c);
 v.omc=1.0f-v.c;
 v.x2=x*x; v.y2=y*y; v.z2=z*z;
 v.xy=x*y*v.omc; v.xz=x*z*v.omc; v.yz=y*z*v.omc;
 v.xs=x*v.s; v.ys=y*v.s; v.zs=z*v.s;
 m_pEntry[0][0]=v.x2*v.omc+v.c;
 m_pEntry[0][1]=v.xy+v.zs; m_pEntry[0][2]=v.xz-v.ys;
 m_pEntry[1][0]=v.xy-v.zs; m_pEntry[1][1]=v.y2*v.omc+v.c; m_pEntry[1][2]=v.yz+v.xs;
 m_pEntry[2][0]=v.xz+v.ys; m_pEntry[2][1]=v.yz-v.xs; m_pEntry[2][2]=v.z2*v.omc+v.c;
}
