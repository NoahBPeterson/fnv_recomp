// Typed implementation of NiAVObject's 0x00a5aa20 base initializer.
#include "fnv_startup_scene.h"
#include "NiRTTI.h"
#include "NiCollisionObject.h"
#include "NiNode.h"
#include "NiBound.h"
#include <cmath>

const NiRTTI* NiAVObject::GetRTTI() const { return &FnvStartup::NiAVObjectRTTI; }

// PC 0109b00c slots 18 and 45. Generic objects share themselves; the
// base effect traversal returns immediately (00a89af0, ret 4).
NiObject* NiAVObject::MakeClone(CloningProcess& process)
{
    return NiObject::MakeClone(process);
}
void NiAVObject::UpdateEffectsDownward(NiDynamicEffectState*) {}


NiAVObject::NiAVObject()
    : m_pkParent(nullptr), m_spCollisionObject(nullptr), m_kWorldBound(nullptr), m_kPropertyList{}, m_uFlags(0x8000e)
{
    m_spControllers = nullptr;
    m_ppkExtra = nullptr;
    m_usExtraDataSize = 0;
    m_usMaxSize = 0;
    NiTransform* transforms[] = {&m_kLocal, &m_kWorld};
    for (auto* transform : transforms)
    {
        for (unsigned row = 0; row < 3; ++row)
            for (unsigned col = 0; col < 3; ++col)
                transform->m_Rotate.m_pEntry[row][col] = row == col ? 1.0f : 0.0f;
        transform->m_Translate.x = transform->m_Translate.y = transform->m_Translate.z = 0.0f;
        transform->m_fScale = 1.0f;
    }
}

// PC 00440460 copies the three components into local translation only.
void NiAVObject::NiAVObject_SetTranslate(const NiPoint3& position)
{
    m_kLocal.m_Translate = position;
}

// PC 008D01E0 and 006427A0 use the world transform, with no absolute value.
float NiAVObject::GetWorldScale() const
{
    return m_kWorld.m_fScale;
}

void NiAVObject::SetWorldScale(float scale)
{
    m_kWorld.m_fScale = scale;
}

// PC 009CDAE0 reads the stored value, without normalizing it.
float NiAVObject::GetLocalScale() const
{
    return m_kLocal.m_fScale;
}

// PC 00440490 normalizes the local scale through 00408820. The separate
// world-scale setter at 006427A0 stores the signed value as-is.
void NiAVObject::NiAVObject_SetScale(float scale)
{
    m_kLocal.m_fScale = static_cast<float>(std::fabs(static_cast<double>(scale)));
}

void NiAVObject::NiAVObject_SetTranslate(NiPoint3* position)
{
    NiAVObject_SetTranslate(*position);
}

void NiAVObject::NiAVObject_SetTranslate_004bc1f0(float x, float y, float z)
{
    m_kLocal.m_Translate.x = x;
    m_kLocal.m_Translate.y = y;
    m_kLocal.m_Translate.z = z;
}
void NiNode::NiAVObject_SetAlwaysDraw(bool enabled)
{
    FnvStartup::SetSceneBits(m_uFlags, 0x800, enabled);
    EnsureWorldBound();
    if (enabled && m_kWorldBound)
        reinterpret_cast<NiBound*>(m_kWorldBound)->m_fBoundRadius = 1.0f;
}
