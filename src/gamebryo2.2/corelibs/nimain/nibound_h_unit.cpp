#include "../../../../include/NiBound.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiTransform.h"

// @fnv 0x00a7fdd0
// pdb: NiBound::Update | NiParticleSystem.obj | debug, call graph, medium
// pdb params: bound, xform
// pdb locals: pnty, yy, rot2, rad, pntz, zz, transscl, rot1, scl, rot0, pntx, xx, res
void NiBound::Update(const NiBound& bound, const NiTransform& transform)
{
    m_kCenter = transform.m_Rotate * bound.m_kCenter;
    m_kCenter *= transform.m_fScale;
    m_kCenter += transform.m_Translate;
    m_fRadius = bound.m_fRadius * transform.m_fScale;
}

// @fnv 0x00a7fea0 - this is a sphere transformed in place, not just a point.
void NiBound::TransformPoint(const NiTransform& transform)
{
    Update(*this, transform);
}
