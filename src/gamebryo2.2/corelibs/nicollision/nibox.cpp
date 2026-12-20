// NiBox is the payload only. NiBoundingVolume reads and writes the tag.
#include "NiStream.h"
#include "NiBox.h"
#include "NiBoxQueries.inl"
#include "fnv_native_stream_bytes.h"

// @fnv 0x00eae5d0
void NiBox::LoadBinary(NiStream& stream)
{
    const auto readPoint = [&](NiPoint3& point) {
        FnvStartup::ReadStreamValue(stream, point.x);
        FnvStartup::ReadStreamValue(stream, point.y);
        FnvStartup::ReadStreamValue(stream, point.z);
    };
    readPoint(m_kCenter);
    for (auto& axis : m_akAxis)
        readPoint(axis);
    FnvStartup::ReadStreamBytes(stream, m_afExtent, sizeof(m_afExtent), sizeof(float));
}

// @fnv 0x00eae630
void NiBox::SaveBinary(NiStream& stream)
{
    const auto writePoint = [&](const NiPoint3& point) {
        FnvStartup::WriteStreamValue(stream, point.x);
        FnvStartup::WriteStreamValue(stream, point.y);
        FnvStartup::WriteStreamValue(stream, point.z);
    };
    writePoint(m_kCenter);
    for (const auto& axis : m_akAxis)
        writePoint(axis);
    FnvStartup::WriteStreamBytes(stream, m_afExtent, sizeof(m_afExtent), sizeof(float));
}

// @fnv 0x00eae520
bool NiBox::operator==(const NiBox& other) const
{
    const auto equal = [](const NiPoint3& a, const NiPoint3& b) {
        return a.x == b.x && a.y == b.y && a.z == b.z;
    };
    if (!equal(m_kCenter, other.m_kCenter))
        return false;
    for (unsigned i = 0; i < 3; ++i)
        if (!equal(m_akAxis[i], other.m_akAxis[i]) || m_afExtent[i] != other.m_afExtent[i])
            return false;
    return true;
}
