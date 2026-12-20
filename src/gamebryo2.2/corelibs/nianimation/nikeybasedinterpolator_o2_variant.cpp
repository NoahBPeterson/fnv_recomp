
// src/gamebryo2.2/corelibs/nianimation/nikeybasedinterpolator_o2_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nianimation/nikeybasedinterpolator.cpp functions whose prologue its flags cannot
// produce (frameless code in an /Od unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.

#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiKeyBasedInterpolator.h"
#include "../../../../include/NiQuaternion.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"
#include <float.h>
// 00AA0AC0 -> 00A88A40. Key metadata belongs to the concrete data object.
void NiKeyBasedInterpolator::LoadBinary(NiStream& stream)
{
    NiInterpolator::LoadBinary(stream);
}

// NiQuaternion component-wise inequality comparison.
// Returns true when any of the four quaternion components differs.
// @fnv 0x0064a290
bool NiQuaternion::operator!=(const NiQuaternion& kOther) const
{
    return m_fW != kOther.m_fW || m_fX != kOther.m_fX || m_fY != kOther.m_fY ||
           m_fZ != kOther.m_fZ;
}

// @fnv 0x00a3ca10
// pdb: NiKeyBasedInterpolator::NiKeyBasedInterpolator | NiKeyBasedInterpolator.obj | retail, upstream name already matches, high
NiKeyBasedInterpolator::NiKeyBasedInterpolator() throw()
{
}

const NiRTTI NiKeyBasedInterpolator::ms_RTTI("NiKeyBasedInterpolator", &NiInterpolator::ms_RTTI);

// @fnv 0x00a3ca30
// A3CA50 is the compiler-generated deleting destructor.
NiKeyBasedInterpolator::~NiKeyBasedInterpolator() = default;

// @fnv 0x00a3ca40
const NiRTTI* NiKeyBasedInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// The shared class has no declaration for the indexed-key helper.
// @fnv 0x00a3ca80
// pdb: NiKeyBasedInterpolator::GetKeyAt | NiKeyBasedInterpolator.obj | retail, object-file run extension, low
// pdb params: uiWhichKey, usChannel
NiAnimationKey* __fastcall GetInterpolatorKey(NiKeyBasedInterpolator* self, void*, unsigned int uiWhichKey,
                                          unsigned short usChannel)
{
    unsigned char stride = self->GetColorKeySize(usChannel);
    NiAnimationKey* keys = self->GetChannelKeys(usChannel);
    return (NiAnimationKey*)((char*)keys + uiWhichKey * stride);
}

// @fnv 0x00a3cbf0
void NiKeyBasedInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
}

#include "../../../../include/NiAnimationKey.h"

static NiAnimationKey* KeyAt(NiAnimationKey* pkKeys, unsigned int uiIndex, unsigned char ucSize)
{
    return (NiAnimationKey*)((char*)pkKeys + uiIndex * ucSize);
}

// @fnv 0x00a3cac0
// pdb: NiKeyBasedInterpolator::GetActiveTimeRange | NiKeyBasedInterpolator.obj | retail, object-file run extension, low
// pdb params: fBeginKeyTime, fEndKeyTime
// pdb locals: ui, pkEndKey, pkBeginKey
void NiKeyBasedInterpolator::GetInterpolatorTimeRange(float& fBeginKeyTime, float& fEndKeyTime) const
{
    fBeginKeyTime = FLT_MAX;
    fEndKeyTime = -FLT_MAX;
    for (unsigned int us = 0; us < GetKeyChannelCount(); us++)
    {
        NiAnimationKey* pkBeginKey = KeyAt(GetChannelKeys(us), 0, GetColorKeySize(us));
        unsigned int uiLast = GetColorKeyCount(us) - 1;
        NiAnimationKey* pkEndKey = KeyAt(GetChannelKeys(us), uiLast, GetColorKeySize(us));
        if (pkBeginKey && pkEndKey)
        {
            if (pkBeginKey->m_fTime < fBeginKeyTime)
                fBeginKeyTime = pkBeginKey->m_fTime;
            if (pkEndKey->m_fTime > fEndKeyTime)
                fEndKeyTime = pkEndKey->m_fTime;
        }
    }
    if (fBeginKeyTime == FLT_MAX && fEndKeyTime == -FLT_MAX)
    {
        fBeginKeyTime = 0.0f;
        fEndKeyTime = 0.0f;
    }
}
