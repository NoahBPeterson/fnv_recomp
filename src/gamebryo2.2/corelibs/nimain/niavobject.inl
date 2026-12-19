
#include "niavobject_types.h"

// PC 0x004eff50 is implemented with the scene update methods in fnv_native_scene_updates.inl.

// @fnv 0x005467e0
// pdb: NiAVObject::CreateBoundIfNone | TESObjectCELL.obj | retail, call graph (shared callers), high
void NiAVObject::EnsureWorldBound()
{
    if (!m_kWorldBound) {
        SetObjectBound(new FourComponentFloatVector(0x100, 0));
        m_kWorldBound->SetCenterAndRadius(NiPoint3::ZERO, 0.0f);
    }
}
