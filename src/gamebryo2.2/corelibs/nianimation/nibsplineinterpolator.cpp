// Gamebryo B-spline interpolators share control-point data and retain a basis cache.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "nibsplineinterpolator_decls.h"
#undef FNV64_NIPOINTER_INLINE_BODIES

// @fnv 0x00a57f20
NiBSplineInterpolator::NiBSplineInterpolator(NiBSplineData* data, NiBSplineBasisData* basis)
    : m_fStartTime(FLT_MAX), m_fEndTime(-FLT_MAX), m_spData(data), m_spBasisData(basis)
{
}

// @fnv 0x00a57f80
// Destruction releases the basis before the data. The compiler emits the
// deleting destructor at A581E0 through NiMemObject's sized delete.
NiBSplineInterpolator::~NiBSplineInterpolator() = default;

// @fnv 0x00a57f70
const NiRTTI* NiBSplineInterpolator::GetRTTI() const
{
    return &ms_RTTI;
}

// @fnv 0x00a58080
void NiBSplineInterpolator::LoadBinary(NiStream& stream)
{
    NiInterpolator::LoadBinary(stream);
    NiTrackStream::Read(stream, m_fStartTime);
    NiTrackStream::Read(stream, m_fEndTime);
    m_spData = static_cast<NiBSplineData*>(stream.DeserializeObject());
    m_spBasisData = static_cast<NiBSplineBasisData*>(stream.DeserializeObject());
}

// @fnv 0x00a57e50
bool NiBSplineInterpolator::RegisterStreamables(NiStream& stream)
{
    if (!NiObject::RegisterStreamables(stream))
        return false;
    if (m_spData)
        m_spData->RegisterStreamables(stream);
    if (m_spBasisData)
        m_spBasisData->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a58160
void NiBSplineInterpolator::SaveBinary(NiStream& stream)
{
    NiObject::SaveBinary(stream);
    NiTrackStream::Write(stream, m_fStartTime);
    NiTrackStream::Write(stream, m_fEndTime);
    stream.SaveLinkID(m_spData.m_pObject);
    stream.SaveLinkID(m_spBasisData.m_pObject);
}

// @fnv 0x00a57e90
bool NiBSplineInterpolator::IsEqual(NiObject* object) const
{
    if (!NiObject::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiBSplineInterpolator*>(object);
    // PC A57EC0 returns immediately on equal times. Otherwise the child
    // comparisons still run, but cannot turn a time mismatch into a match.
    if (m_fStartTime == other->m_fStartTime && m_fEndTime == other->m_fEndTime)
        return true;
    if (m_spData) {
        if (!other->m_spData || !m_spData->IsEqual(other->m_spData.m_pObject))
            return false;
    } else if (other->m_spData) {
        return false;
    }
    if (m_spBasisData && other->m_spBasisData)
        m_spBasisData->IsEqual(other->m_spBasisData.m_pObject);
    return false;
}

// @fnv 0x00a58200
void NiBSplineInterpolator::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiInterpolator::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fStartTime", m_fStartTime));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fEndTime", m_fEndTime));
    if (m_spData)
        m_spData->GetViewerStrings(strings);
    if (m_spBasisData)
        m_spBasisData->GetViewerStrings(strings);
}

// @fnv 0x00a57d60
void NiBSplineInterpolator::GetInterpolatorTimeRange(float& begin, float& end) const
{
    // The PC tests the incoming references, not the stored range.
    if (begin == FLT_MAX && end == -FLT_MAX) {
        begin = end = 0.0f;
        return;
    }
    begin = m_fStartTime;
    end = m_fEndTime;
}

// PC A8F410 returns null without cloning or setting up dependencies.
NiInterpolator* NiBSplineInterpolator::CloneForTimeRange(float, float)
{
    return nullptr;
}

// PC EE8990. Only the compact subclasses override this slot.
bool NiBSplineInterpolator::IsCompressed() const
{
    return false;
}

// @fnv 0x00a57e00
// GetControlPointCount: a valid handle requires a corresponding basis.
unsigned int NiBSplineInterpolator::vf56(unsigned short channel)
{
    if (channel >= GetChannelCount() || !m_spData || GetChannelHandle(channel) == 0xffff)
        return 0;
    return m_spBasisData->GetBSplineBasis().m_iNumControlPoints;
}

// @fnv 0x00a57da0
// GetAllocatedSize: the PC queries compression, dimension, then count.
unsigned int NiBSplineInterpolator::vf61(unsigned short channel)
{
    const unsigned int width = IsCompressed() ? 2 : 4;
    const unsigned int dimension = GetDimension(channel);
    return dimension * vf56(channel) * width;
}
