#pragma once

#include "bhkconvert_decls.h"
#pragma strict_gs_check(on)
// @fnv 0x0056df80
// pdb: bhkBoxShape::Init | TESObjectREFR.obj | retail, object-file run extension, low
// pdb note: debug build links it to bhkRigidBodyCinfo::FromHK
// pdb params: arExt
// pdb locals: ci
hkTransform& FromHK(hkTransform& out, const NiTransform& in)
{
    // PC 0x006815c0 just returns this. It does not access a list in either call.
    VisitAndFetchThree(out.getRotationMember(), in.m_Rotate);
    hkVector4 position;
    out.bhkRigidBodyCinfo_SetPosition(NI2HK(position, in.m_Translate));
    return out;
}

#pragma strict_gs_check(on)
// @fnv 0x00458620
NiPoint3& SetNiPoint3FromHkVector4(NiPoint3& out, const hkVector4& in)
{
    // These output lanes are initialized by FUN_00458700.
    __m128 x, y, z;
    out.x = HK2NI(in.hkVector4_getSimdAt(reinterpret_cast<hkSimdReal&>(x), 0).getReal());
    out.y = HK2NI(in.hkVector4_getSimdAt(reinterpret_cast<hkSimdReal&>(y), 1).getReal());
    out.z = HK2NI(in.hkVector4_getSimdAt(reinterpret_cast<hkSimdReal&>(z), 2).getReal());
    return out;
}
