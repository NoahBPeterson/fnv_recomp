
// src/gamebryo2.2/corelibs/nimain/nishadeproperty.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/nishadeproperty.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiStream.h"
#include "NiShadeProperty.h"
#include "NiPointer.h"
#include <cstddef>

#if defined(_M_IX86)
static_assert(sizeof(NiShadeProperty) == 0x20);
static_assert(offsetof(NiShadeProperty, m_uFlags) == 0x18);
static_assert(offsetof(NiShadeProperty, iShaderPropertyType) == 0x1c);
#endif

// All three PC construction paths start from this state.
NiShadeProperty::NiShadeProperty() : m_uFlags(1), iShaderPropertyType(-1) {}
// @fnv 0x00a81460 (scalar deleting destructor)
NiShadeProperty::~NiShadeProperty() = default;

// @fnv 0x00a814e0
NiObject* NiShadeProperty::CreateObject()
{
    return new NiShadeProperty;
}

// @fnv 0x00a81480
NiObject* NiShadeProperty::MakeClone(CloningProcess& cloning)
{
    auto* copy = new NiShadeProperty;
    // 00a5d7a0 jumps to the parent copy. Only the flag word follows;
    // the clone keeps its initial shader type, not the source's.
    NiObjectNET::CopyMemberData(copy, cloning);
    copy->m_uFlags = m_uFlags;
    return copy;
}

// Slots 19-22 live with NiProperty in fnv_native_objectnet_stream.inl.
// @fnv 0x00a9a5b0 (also used for the culling property's low bit)
bool NiShadeProperty::IsEqual(NiObject* other) const
{
    return NiProperty::IsEqual(other) &&
           ((m_uFlags ^ static_cast<NiShadeProperty*>(other)->m_uFlags) & 1) == 0;
}

// 011f5ae8: startup, property-state reset and shutdown share one owner.
NiPointer<NiShadeProperty> NiShadeProperty::ms_pDefaultProperty;

NiShadeProperty* NiShadeProperty::GetDefault()
{
    return ms_pDefaultProperty.m_pObject;
}

// @fnv 0x00a81520
void NiShadeProperty__SDMInit()
{
    NiShadeProperty::ms_pDefaultProperty = new NiShadeProperty;
}

// @fnv 0x00a81590
void NiShadeProperty__SDMShutdown()
{
    NiShadeProperty::ms_pDefaultProperty = nullptr;
}
