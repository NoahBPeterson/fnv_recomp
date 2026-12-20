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

// PC 0x00439360 clears the destination field, then ORs the shifted
// low word without masking the input. Callers select the valid mode bits.
static unsigned short SetAlphaField(unsigned short flags, unsigned value, unsigned mask, unsigned shift)
{
    return static_cast<unsigned short>((flags & ~mask) | ((value & 0xffffu) << shift));
}

// @fnv 0x00439340
void NiAlphaProperty::NiAlphaProperty_SetSrcBlendMode(int mode)
{
    m_uFlags = SetAlphaField(m_uFlags, mode, 0x001e, 1);
}

// @fnv 0x00439390
void NiAlphaProperty::NiAlphaProperty_SetDestBlendMode(int mode)
{
    m_uFlags = SetAlphaField(m_uFlags, mode, 0x01e0, 5);
}

// @fnv 0x004393e0
void NiAlphaProperty::SetTestMode(unsigned short mode)
{
    m_uFlags = SetAlphaField(m_uFlags, mode, 0x1c00, 10);
}

// @fnv 0x0094db80
void NiAlphaProperty::NiAlphaProperty_SetTestRef(unsigned char reference)
{
    m_ucAlphaTestRef = reference;
}
