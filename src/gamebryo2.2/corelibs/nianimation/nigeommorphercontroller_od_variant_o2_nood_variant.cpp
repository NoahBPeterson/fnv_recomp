
// src/gamebryo2.2/corelibs/nianimation/nigeommorphercontroller_od_variant_o2_nood_variant.cpp - flag-variant unit created 2026-10-27 by flag_proofs.py: contributor code for these functions matched byte for
// byte only under /MT /O2 /GS /EHsc /Gy (unit src/gamebryo2.2/corelibs/nianimation/nigeommorphercontroller_od_variant.cpp lists /MT /Od /Oy- /GS /EHsc /Gy). Declarations copied from that unit's skeleton; move the functions
// to their real unit once identified.

// src/gamebryo2.2/corelibs/nianimation/nigeommorphercontroller_od_variant.cpp - flag-variant unit created 2026-10-17 by flag_variants.py for src/gamebryo2.2/corelibs/nianimation/nigeommorphercontroller.cpp functions whose prologue its flags cannot
// produce (ebp frame in an /O2 unit). Declarations copied from that unit's skeleton; move the functions to their real unit once identified.
// gamebryo2.2/corelibs/nianimation/nigeommorphercontroller.cpp
// NiGeomMorpherController: morph-target interpolator management.
#include "NiRefObject_inline.h"
#include "nigeommorphercontroller.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiFloatInterpolator.h"
#include "../../../../include/NiBlendFloatInterpolator.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/StrArr.h"

#include <string.h>
#include <stdio.h>
NiFixedString::operator const char*() const
{
    return m_kHandle;
}
char* NiGetViewerString_00a7d510(const char*, unsigned int);
void* NiMalloc(unsigned int);
__forceinline void StrArr::append(char*& value)
{
    unsigned int index = m_usSize;
    if (index >= m_usMaxSize)
        SetSize(index + m_usGrowBy);
    SetAt(index, value);
}
__declspec(noinline) void StrArr::SetAt(unsigned int index, char*& value)
{
    if (index >= m_usSize)
    {
        m_usSize = (unsigned short)(index + 1);
        if (value)
            ++m_usESize;
    }
    else if (value)
    {
        if (!m_pBase[index])
            ++m_usESize;
    }
    else if (m_pBase[index])
        m_usESize += 0xffff;
    m_pBase[index] = value;
}
struct MorphViewer : NiGeomMorpherController
{
    void NiGeomMorpherController_GetViewerStrings(StrArr*);
};
// @fnv 0x00a3b700
// src: XBOX_PDB 0x00a3b700
// pdb: NiGeomMorpherController::GetViewerStrings | NiGeomMorpherController.obj | retail, string-set bridge, high
// pdb params: pkStrings
// pdb locals: icount, n, pstring, pinterp, pblendFloatInterp, string, ptarget, uiLen, pfloatInterp
void MorphViewer::NiGeomMorpherController_GetViewerStrings(StrArr* pkStrings)
{
    union HeaderScratch
    {
        char* text;
        unsigned int count;
    } header;
    {
        header.text = NiViewerStrings_NiGetViewerString_Title(NiControllerTypes::GeomMorpher.m_pcName);
        pkStrings->append(header.text);
        header.text = NiGetViewerString_00a7d510("NumTargets",
                                   m_spMorphData.m_pObject ? m_spMorphData.m_pObject->m_uiNumTargets : 0);
        pkStrings->append(header.text);
        header.text =
            NiGetViewerString_00a7d510("NumVertsPerTarget",
                         m_spMorphData.m_pObject ? m_spMorphData.m_pObject->m_uiNumVertsPerTarget : 0);
        pkStrings->append(header.text);
    }
    header.count = m_spMorphData.m_pObject ? m_spMorphData.m_pObject->m_uiNumTargets : 0;
    float value;
    unsigned int i = 0;
    if (i < header.count)
    {
        unsigned int offset = 0;
        do
        {
            NiMorphData::MorphTarget* target =
                i < m_spMorphData.m_pObject->m_uiNumTargets
                    ? reinterpret_cast<NiMorphData::MorphTarget*>(
                          reinterpret_cast<char*>(m_spMorphData.m_pObject->m_aMorphTargets) + offset)
                    : 0;
            NiInterpolator* interpolator = GetInterpolator(static_cast<unsigned short>(i));
            char buffer[256];
            if (interpolator)
            {
                auto* blend = static_cast<NiBlendFloatInterpolator*>(interpolator->DynamicCast(&NiBlendFloatInterpolator::ms_RTTI));
                auto* scalar = static_cast<NiFloatInterpolator*>(interpolator->DynamicCast(&NiFloatInterpolator::ms_RTTI));
                if (blend || scalar)
                {
                    value = blend ? blend->m_fFloatValue : scalar->m_fFloatValue;
                    sprintf(buffer, "%d %s = %0.2f", i, static_cast<const char*>(target->GetName()), (double)value);
                }
                else
                    goto no_val;
            }
            else
            {
            no_val:
                sprintf(buffer, "%d %s", i, static_cast<const char*>(target->GetName()));
            }
            unsigned int bytes = strlen(buffer) + 3;
            char* copy = static_cast<char*>(NiMalloc(bytes));
            strcpy_s(copy, bytes, buffer);
            unsigned int index = pkStrings->m_usSize;
            if (index >= pkStrings->m_usMaxSize)
                pkStrings->SetSize(index + pkStrings->m_usGrowBy);
            if (index >= pkStrings->m_usSize)
            {
                pkStrings->m_usSize = index + 1;
                if (copy)
                    ++pkStrings->m_usESize;
            }
            else if (copy)
            {
                if (!pkStrings->m_pBase[index])
                    ++pkStrings->m_usESize;
            }
            else if (pkStrings->m_pBase[index])
                pkStrings->m_usESize += 0xffff;
            offset += sizeof(NiMorphData::MorphTarget);
            pkStrings->m_pBase[index] = copy;
            ++i;
        } while (i < header.count);
    }
}
