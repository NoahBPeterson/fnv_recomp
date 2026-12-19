// Property stream methods are shared with the scene support library.
// 0x00a5d7f0: fnv_native_objectnet_stream.inl (NiProperty::LoadBinary).
// 0x00a5d7c0: fnv_native_scene_updates.inl (NiProperty::Update).
#include "NiAlphaProperty.h"

// Shared by debug text, water, the sky and model setup. The PC mask is
// read as a word; the following alpha-test threshold is a separate byte.
#if !defined(_WIN64)
static_assert(offsetof(NiAlphaProperty, m_uFlags) == 0x18, "PC alpha flags");
#endif

// @fnv 0x00633ba0
void NiAlphaProperty::NiAlphaProperty_SetBit(bool enabled, unsigned short mask)
{
    if (enabled)
        m_uFlags |= mask;
    else
        m_uFlags &= ~mask;
}

// @fnv 0x0049ed90
void NiAlphaProperty::NiAlphaProperty_SetAlphaBlending(bool enabled)
{
    NiAlphaProperty_SetBit(enabled, 1);
}

// @fnv 0x004393c0
void NiAlphaProperty::SetFlag512(bool enabled)
{
    NiAlphaProperty_SetBit(enabled, 0x200);
}

// @fnv 0x00636000
void NiAlphaProperty::NiAlphaProperty_SetNoSorter(bool enabled)
{
    NiAlphaProperty_SetBit(enabled, 0x2000);
}
