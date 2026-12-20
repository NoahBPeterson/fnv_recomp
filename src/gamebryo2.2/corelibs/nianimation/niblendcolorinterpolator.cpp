
// src/gamebryo2.2/corelibs/nianimation/niblendcolorinterpolator.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nianimation/niblendcolorinterpolator.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

#include "niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h"
#include "../../../../include/NiBlendColorInterpolator.h"
#include "../../../../include/NiRTTI.h"

// @fnv 0x00a56040
// src: XBOX_PDB 0x00a56040
void NiBlendColorInterpolator::SaveBinary(NiStream& kStream)
{
    NiBlendInterpolator::SaveBinary(kStream);
    m_kColorValue.SaveBinary(kStream);
}

const NiRTTI NiBlendColorInterpolator::ms_RTTI("NiBlendColorInterpolator", &NiBlendInterpolator::ms_RTTI);

// @fnv 0x00a56060
const NiRTTI* NiBlendColorInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a55ff0
NiObject* __cdecl NiBlendColorInterpolator::CreateObject()
{
    return new NiBlendColorInterpolator(false, 0.f, 0);
}

// Initialize the cached color to the invalid sentinel.
// @fnv 0x00a55f80
// pdb: NiBlendColorInterpolator::NiBlendColorInterpolator | NiBlendColorInterpolator.obj | retail, call graph, high
// pdb params: bManagerControlled, fWeightThreshold, ucArraySize
NiBlendColorInterpolator::NiBlendColorInterpolator(bool bManagerControlled, float fWeightThreshold, unsigned char ucArraySize)
    : NiBlendInterpolator(bManagerControlled, fWeightThreshold, ucArraySize), m_kColorValue(NiInterpolator::INVALID_COLOR)
{
    m_bValidValue = 0;
}

// @fnv 0x00a56070
NiBlendColorInterpolator::~NiBlendColorInterpolator() = default;

// @fnv 0x00a56460
// src: GAMEBRYO_LIB 0x00a56460
void NiBlendColorInterpolator::LoadBinary(NiStream& kStream)
{
    NiBlendInterpolator::LoadBinary(kStream);
    m_kColorValue.LoadBinary(kStream);
    if (m_kColorValue != NiInterpolator::INVALID_COLOR)
        m_bValidValue = true;
}

// Tests whether the interpolator supports color values.
// @fnv 0x00a55fd0
// src: XBOX_PDB 0x00a55fd0
// pdb: NiBlendColorInterpolator::InterpolatorIsCorrectType | NiBlendColorInterpolator.obj | debug, upstream name already matches, high
// pdb params: pkInterpolator
bool NiBlendColorInterpolator::InterpolatorIsCorrectType(NiInterpolator* interpolator)
{
    return interpolator->IsColorAValueSupported();
}

// @fnv 0x00a56090
NiObject* NiBlendColorInterpolator::MakeClone(CloningProcess& process)
{
    auto* copy = new NiBlendColorInterpolator(false, 0.f, 0);
    NiBlendInterpolator::CopyMembers(copy, process);
    copy->m_kColorValue = m_kColorValue;
    copy->m_bValidValue = m_bValidValue;
    return copy;
}

// @fnv 0x00a56400
bool NiBlendColorInterpolator::UpdateColorA(float time, NiObjectNET* target, NiColorA& value)
{
    bool result = false;
    if (m_ucInterpCount == 1)
        result = StoreSingleValue(time, target, value);
    else if (m_ucInterpCount)
    {
        NormalizeWeights();
        result = UpdateBlend(time, target, value);
    }
    m_fLastTime = time;
    return result;
}

// @fnv 0x00a56110
bool NiBlendColorInterpolator::StoreSingleValue(float time, NiObjectNET* target, NiColorA& value)
{
    if (m_uFlags & 1)
        time = m_fSingleTime;
    if (time == INVALID_TIME)
        return false;
    // Unlike a multi-child update, this path never changes the validity byte.
    const bool valid = m_pkSingleInterpolator->UpdateColorA(time, target, m_kColorValue);
    if (!valid)
        m_kColorValue = NiInterpolator::INVALID_COLOR;
    value = m_kColorValue;
    return valid;
}

// @fnv 0x00a564a0
bool NiBlendColorInterpolator::IsEqual(NiObject* object) const
{
    return NiBlendInterpolator::IsEqual(object) &&
           !(m_kColorValue != static_cast<NiBlendColorInterpolator*>(object)->m_kColorValue);
}

extern int DAT_01096f1c;
char* NiViewerStrings_NiGetViewerString_Title(const char* name);

struct ArraySource
{
    virtual ~ArraySource();
    void* m_pBase;
    unsigned short m_usMaxSize;
    unsigned short m_usSize;
    unsigned short m_usESize;
    unsigned short m_usGrowBy;
    void FUN_0096ad30(unsigned int newSize);
    void FUN_0096ae90(unsigned int index, void** result);
};
struct BlendViewerStrings
{
    void AppendInterpolatorStrings(ArraySource* pkStrings);
};
struct AssignmentMember
{
    void* ToString(const int*);
};
// Calls FUN_00a38080, then appends the result of FUN_00a7d330 and a member lookup from offset 0x30 into the array source, growing it as needed.
// @fnv 0x00a564d0
// pdb: NiBlendColorInterpolator::GetViewerStrings | NiBlendColorInterpolator.obj | retail, string-set bridge, high
// pdb params: pkStrings
void NiBlendColorInterpolator::AppendTwoEntries(ArraySource* pkStrings)
{
    reinterpret_cast<BlendViewerStrings*>(this)->AppendInterpolatorStrings(pkStrings);
    void* result = NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName);
    unsigned int index = pkStrings->m_usSize;
    if (index >= pkStrings->m_usMaxSize)
        pkStrings->FUN_0096ad30(index + pkStrings->m_usGrowBy);
    pkStrings->FUN_0096ae90(index, &result);
    result = reinterpret_cast<AssignmentMember*>(reinterpret_cast<char*>(this) + 0x30)->ToString(&DAT_01096f1c);
    index = pkStrings->m_usSize;
    if (index >= pkStrings->m_usMaxSize)
        pkStrings->FUN_0096ad30(index + pkStrings->m_usGrowBy);
    pkStrings->FUN_0096ae90(index, &result);
}

// @fnv 0x00a561c0
bool NiBlendColorInterpolator::UpdateBlend(float time, NiObjectNET* target, NiColorA& value)
{
    m_bValidValue = 0;
    m_kColorValue = NiColorA(0.f, 0.f, 0.f, 0.f);
    float total = 1.f;
    for (unsigned i = 0; i < m_ucArraySize; ++i)
    {
        const auto& item = m_pkInterpArray[i];
        auto* child = item.m_spControllerInterpolator.m_pObject;
        if (!child || !(item.m_fNormalizedWeight > 0.f))
            continue;
        const float when = (m_uFlags & 1) ? item.m_fLastEvaluationTime : time;
        NiColorA sample(0.f, 0.f, 0.f, 0.f);
        if (when == INVALID_TIME || !child->UpdateColorA(when, target, sample))
        {
            total -= m_pkInterpArray[i].m_fNormalizedWeight;
            continue;
        }
        // Re-read the slot after dispatch, as a child may have changed the weight.
        const float weight = m_pkInterpArray[i].m_fNormalizedWeight;
        m_kColorValue.r += sample.r * weight;
        m_kColorValue.g += sample.g * weight;
        m_kColorValue.b += sample.b * weight;
        m_kColorValue.a += sample.a * weight;
        m_bValidValue = 1;
    }
    if (m_bValidValue)
    {
        m_kColorValue.r /= total;
        m_kColorValue.g /= total;
        m_kColorValue.b /= total;
        m_kColorValue.a /= total;
    }
    else
        m_kColorValue = NiInterpolator::INVALID_COLOR;
    value = m_kColorValue;
    return m_bValidValue != 0;
}
