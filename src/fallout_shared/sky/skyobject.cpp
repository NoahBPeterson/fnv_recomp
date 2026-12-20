// SkyObject::spRoot is a plain NiNode in all sky components.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../include/SkyObject.h"

// @fnv 0x0063f830
SkyObject::SkyObject() : spRoot(static_cast<NiNode*>(nullptr))
{
    spRoot = static_cast<NiNode*>(nullptr);
}

// @fnv 0x0063f8d0
// The compiler emits the scalar deleting destructor (0063f8a0).
SkyObject::~SkyObject()
{
    spRoot = static_cast<NiNode*>(nullptr);
}

// SkyObject vtable 0104f0f8, slot 1 (007fa950, shared pointer accessor).
NiNode* SkyObject::GetRoot()
{
    return spRoot.m_pObject;
}

// @fnv 0x0063f940
void SkyObject::Initialize(NiNode* apSkyRoot)
{
    spRoot = new NiNode(0);
    // 004902f0 and 00635fe0 set these two bits before virtual attachment.
    spRoot.m_pObject->m_uFlags |= 0x02u | 0x20u;
    apSkyRoot->AttachChildInAvailableSlot(spRoot.m_pObject, true);
}

// SkyObject vtable slot 3 points to 008d0600: returns with ret 8,
// without reading either argument or modifying the component.
void SkyObject::Update(Sky*, float)
{
}
