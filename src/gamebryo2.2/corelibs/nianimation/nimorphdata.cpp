// Gamebryo NiMorphData. All vertex and target arrays use the game heap;
// the NiMemObject sized allocator is only for the enclosing NiMorphData.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/NiMorphData.h"
#undef FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/MemoryManagerGlobals.h"
#include "../../../../include/NiInterpolator.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiTrackStream.h"
#include "../../../../include/NiViewerStrings.h"
#include "NiRefObject_inline.h"

inline void NiInterpolator::DecRefCount()
{
    NiRefObject::DecRefCount();
}

// @fnv 0x00a415e0
const NiRTTI* NiMorphData::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a415f0
NiMorphData::MorphTarget::MorphTarget()
    : m_aTargetVerts(nullptr), m_fLegacyWeight(0.f), m_spLegacyInterpolator()
{}

// @fnv 0x00a41610
NiMorphData::MorphTarget::~MorphTarget()
{
    g_memoryManager.Deallocate(m_aTargetVerts);
    // The interpolator and then the fixed string release after the body.
}

void* NiMorphData::MorphTarget::operator new[](size_t bytes)
{
    return g_memoryManager.Allocate(bytes);
}

void NiMorphData::MorphTarget::operator delete[](void* p)
{
    g_memoryManager.Deallocate(p);
}

// PC 00A41A00 and 00A41660 are the compiler-generated deleting destructors.
NiMorphData::~NiMorphData()
{
    delete[] m_aMorphTargets;
}

// @fnv 0x00a57850
void NiMorphData::MorphTarget::RegisterName(NiStream& stream)
{
    stream.RegisterFixedString(m_kName);
}

// @fnv 0x00a41710
bool NiMorphData::RegisterStreamables(NiStream& stream)
{
    if (!NiObject::RegisterStreamables(stream))
        return false;
    for (unsigned int i = 0; i < m_uiNumTargets; ++i)
        m_aMorphTargets[i].RegisterName(stream);
    return true;
}

// @fnv 0x00a41770
void __cdecl ReadElements(NiStream* stream, float* values, unsigned int count)
{
    unsigned int width = sizeof(float);
    auto* input = stream->m_pkIstr;
    input->m_uiAbsoluteCurrentPos += input->m_pfnRead(input, values,
                                                     count * sizeof(float), &width, 1);
}

// @fnv 0x00a417b0
void __cdecl NiPoint3_SaveBinary(void* stream, void* values, unsigned int count)
{
    unsigned int width = sizeof(float);
    auto* output = static_cast<NiStream*>(stream)->m_pkOstr;
    output->m_uiAbsoluteCurrentPos += output->m_pfnWrite(output, values, count * sizeof(float), &width, 1);
}

// @fnv 0x00a417f0
bool NiMorphData::MorphTarget::IsEqual(const MorphTarget& other, unsigned int vertices) const
{
    for (unsigned int i = 0; i < vertices; ++i)
    {
        const auto& a = m_aTargetVerts[i];
        const auto& b = other.m_aTargetVerts[i];
        if (a.x != b.x || a.y != b.y || a.z != b.z)
            return false;
    }
    return m_kName.m_kHandle == other.m_kName.m_kHandle;
}

// @fnv 0x00a418a0
bool NiMorphData::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    auto* other = static_cast<NiMorphData*>(object);
    if (m_uiNumTargets != other->m_uiNumTargets || m_uiNumVertsPerTarget != other->m_uiNumVertsPerTarget ||
        m_bRelativeTargets != other->m_bRelativeTargets)
        return false;
    for (unsigned int i = 0; i < m_uiNumTargets; ++i)
        if (!m_aMorphTargets[i].IsEqual(other->m_aMorphTargets[i], m_uiNumVertsPerTarget))
            return false;
    return true;
}

// @fnv 0x00a41940
void NiMorphData::MorphTarget::LoadBinary(NiStream& stream, unsigned int vertices)
{
    if (stream.m_uiNifFileVersion < 0x14010001)
        stream.ReadFixedString(m_kName);
    else
        stream.ReadStringTableEntry(m_kName);
    if (stream.m_uiNifFileVersion >= 0x0a010068 && stream.m_uiNifFileVersion < 0x14010003)
        NiTrackStream::Read(stream, m_fLegacyWeight);

    m_aTargetVerts = static_cast<NiPoint3*>(g_memoryManager.Allocate(vertices * sizeof(NiPoint3)));
    ReadElements(&stream, reinterpret_cast<float*>(m_aTargetVerts), 3 * vertices);
}

// @fnv 0x00a41d90
void NiMorphData::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_uiNumTargets);
    NiTrackStream::Write(stream, m_uiNumVertsPerTarget);
    NiTrackStream::Write(stream, static_cast<unsigned char>(m_bRelativeTargets));
    for (unsigned int i = 0; i < m_uiNumTargets; ++i)
    {
        auto& target = m_aMorphTargets[i];
        stream.WriteFixedString(target.m_kName);
        if (m_uiNumVertsPerTarget)
            NiPoint3_SaveBinary(&stream, target.m_aTargetVerts, 3 * m_uiNumVertsPerTarget);
    }
}

// @fnv 0x00a41ea0
void NiMorphData::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumTargets", m_uiNumTargets));
    AppendViewerString(*strings, NiGetViewerString_00a7d510("m_uiNumVertsPerTarget", m_uiNumVertsPerTarget));
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title("MorphTargets"));
    for (unsigned int i = 0; i < m_uiNumTargets; ++i)
        AppendViewerString(*strings, NiGetViewerString_00a7d5e0("m_pcName", m_aMorphTargets[i].m_kName.m_kHandle));
}
