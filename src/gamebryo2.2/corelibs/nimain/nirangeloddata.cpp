#include "../../../../include/NiRangeLODData.h"
#include "../../../../include/NiCamera.h"
#include "../../../../include/NiLODNode.h"
#include "../../../../include/NiRTTI.h"
#include "fnv_native_stream_bytes.h"
#include "fnv_native_nistream.h"
#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <new>

void* _NiMalloc_00aa1070(unsigned);
void _NiFree_00aa10f0(void*);
void AppendNativeViewerTitle(NiViewerStringsArray*, const NiRTTI&);
void AppendNativeViewerText(NiViewerStringsArray*, const char*, const char*);

static_assert(sizeof(NiRangeLODData::Range) == 16);
#if defined(_M_IX86)
static_assert(sizeof(NiRangeLODData) == 0x28);
static_assert(offsetof(NiRangeLODData, m_kWorldCenter) == 0x14);
static_assert(offsetof(NiRangeLODData, m_uiRangeCount) == 0x20);
static_assert(offsetof(NiCamera, m_fLODAdjust) == 0x110);
#endif

// PC 0x011f5ef8, initialized at 0x00fb63d0.
const NiRTTI NiRangeLODData::ms_RTTI("NiRangeLODData", &NiLODData::ms_RTTI);

// @fnv 0x00a976f0
const NiRTTI* NiRangeLODData::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a97700
NiRangeLODData::NiRangeLODData() noexcept : m_uiRangeCount(0), m_pRanges(nullptr)
{
    m_kCenter.x = m_kCenter.y = m_kCenter.z = 0;
    m_kWorldCenter = m_kCenter;
}

// The compiler supplies the scalar deleting destructor at PC 0x00a97740.
NiRangeLODData::~NiRangeLODData()
{
    _NiFree_00aa10f0(m_pRanges);
}

// @fnv 0x00a978a0
void NiRangeLODData::SetRangeCount(unsigned count)
{
    if (count == m_uiRangeCount)
        return;
    if (count > UINT_MAX / sizeof(Range))
        throw std::length_error("LOD range size overflow");
    Range* ranges = nullptr;
    if (count)
    {
        ranges = static_cast<Range*>(_NiMalloc_00aa1070(count * sizeof(Range)));
        if (!ranges)
            throw std::bad_alloc();
        const unsigned kept = count < m_uiRangeCount ? count : m_uiRangeCount;
        if (kept)
            std::memcpy(ranges, m_pRanges, kept * sizeof(Range));
        if (count > kept)
            std::memset(ranges + kept, 0, (count - kept) * sizeof(Range));
    }
    _NiFree_00aa10f0(m_pRanges);
    m_pRanges = ranges;
    m_uiRangeCount = count;
}

// @fnv 0x00a97690
bool NiRangeLODData::IsEqual(NiObject* object) const
{
    if (!object || object->GetRTTI() != &ms_RTTI)
        return false;
    const auto* other = static_cast<const NiRangeLODData*>(object);
    if (m_uiRangeCount != other->m_uiRangeCount)
        return false;
    for (unsigned i = 0; i < m_uiRangeCount; ++i)
        if (m_pRanges[i].m_fNearPlane != other->m_pRanges[i].m_fNearPlane ||
            m_pRanges[i].m_fFarPlane != other->m_pRanges[i].m_fFarPlane)
            return false;
    return true;
}

// @fnv 0x00a97c00
NiObject* CreateRangeLODData() { return new NiRangeLODData; }

// @fnv 0x00a97c50
NiLODData* NiRangeLODData::Duplicate()
{
    auto copy = std::make_unique<NiRangeLODData>();
    copy->m_kCenter = m_kCenter;
    copy->SetRangeCount(m_uiRangeCount);
    if (m_uiRangeCount)
        std::memcpy(copy->m_pRanges, m_pRanges, m_uiRangeCount * sizeof(Range));
    return copy.release();
}

const float DAT_01015f5c = -3.402823466e+38F;
const float DAT_010a0730 = 3.402823466e+38F;
// @fnv 0x00a979e0
// pdb: NiRangeLODData::GetLODIndex | NiRangeLODData.obj | retail, object-file run extension, low
// pdb params: iLODLevel
// pdb locals: iLastIndex, fMinDistance, iLLoop, fMinNear, iRLoop
int NiRangeLODData::GetLODIndex(int rank) const
{
    if (rank <= 0)
        rank = 0;
    rank = rank < static_cast<int>(m_uiRangeCount) - 1 ? rank : static_cast<int>(m_uiRangeCount) - 1;
    float threshold = DAT_01015f5c;
    int selected = -1;
    for (int step = 0; step <= rank; ++step)
    {
        float nearest = DAT_010a0730;
        for (int index = 0; index < static_cast<int>(m_uiRangeCount); ++index)
        {
            if (m_pRanges[index].m_fNearPlane > threshold &&
                m_pRanges[index].m_fNearPlane <= nearest)
            {
                threshold = m_pRanges[index].m_fNearPlane;
                selected = index;
                nearest = m_pRanges[index].m_fNearPlane;
            }
        }
    }
    return selected;
}

// @fnv 0x00a97ba0
void NiRangeLODData::CopyTo(NiRangeLODData* dest, CloningProcess*)
{
    if (dest == this)
        return;
    dest->SetRangeCount(m_uiRangeCount);
    dest->m_kCenter = m_kCenter;
    dest->m_kWorldCenter = m_kWorldCenter;
    if (m_uiRangeCount)
        std::memcpy(dest->m_pRanges, m_pRanges, m_uiRangeCount * sizeof(Range));
}

// @fnv 0x00a97ce0
NiObject* NiRangeLODData::MakeClone(CloningProcess& cloning)
{
    auto copy = std::make_unique<NiRangeLODData>();
    CopyTo(copy.get(), &cloning);
    return copy.release();
}

// The stream stores only local coordinates and planes, never the cached world values.
// @fnv 0x00a97e20
void NiRangeLODData::LoadBinary(NiStream& stream)
{
    NiLODData::LoadBinary(stream);
    FnvStartup::ReadStreamValue(stream, m_kCenter.x);
    FnvStartup::ReadStreamValue(stream, m_kCenter.y);
    FnvStartup::ReadStreamValue(stream, m_kCenter.z);
    unsigned count;
    FnvStartup::ReadStreamValue(stream, count);
    if (count > 0x10000000u / sizeof(Range) ||
        count > FnvNif::RemainingBlockBytes(stream) / (2 * sizeof(float)))
        throw std::length_error("Invalid NIF LOD range count");
    SetRangeCount(count);
    for (unsigned i = 0; i < count; ++i)
    {
        FnvStartup::ReadStreamValue(stream, m_pRanges[i].m_fNearPlane);
        FnvStartup::ReadStreamValue(stream, m_pRanges[i].m_fFarPlane);
    }
}

// @fnv 0x00a97d60
void NiRangeLODData::SaveBinary(NiStream& stream)
{
    NiLODData::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_kCenter.x);
    FnvStartup::WriteStreamValue(stream, m_kCenter.y);
    FnvStartup::WriteStreamValue(stream, m_kCenter.z);
    FnvStartup::WriteStreamValue(stream, m_uiRangeCount);
    for (unsigned i = 0; i < m_uiRangeCount; ++i)
    {
        FnvStartup::WriteStreamValue(stream, m_pRanges[i].m_fNearPlane);
        FnvStartup::WriteStreamValue(stream, m_pRanges[i].m_fFarPlane);
    }
}

// @fnv 0x00a97ef0
void NiRangeLODData::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendNativeViewerTitle(strings, ms_RTTI);
    const auto point = [strings](const char* name, const NiPoint3& p) {
        char value[96];
        sprintf_s(value, "(%g,%g,%g)", p.x, p.y, p.z);
        AppendNativeViewerText(strings, name, value);
    };
    point("m_kCenter", m_kCenter);
    point("m_kWorldCenter", m_kWorldCenter);
    for (unsigned i = 0; i < m_uiRangeCount; ++i)
    {
        char label[32], value[64];
        sprintf_s(label, "range[%u]", i);
        sprintf_s(value, "%g   %g", m_pRanges[i].m_fNearPlane, m_pRanges[i].m_fFarPlane);
        AppendNativeViewerText(strings, label, value);
    }
}

// @fnv 0x00a97780
void NiRangeLODData::UpdateWorldData(NiLODNode* node)
{
    const auto& world = node->m_kWorld;
    const auto& rotation = world.m_Rotate.m_pEntry;
    const float x = world.m_fScale * m_kCenter.x;
    const float y = world.m_fScale * m_kCenter.y;
    const float z = world.m_fScale * m_kCenter.z;
    for (unsigned row = 0; row < 3; ++row)
        m_kWorldCenter.components[row] = rotation[row][0] * x + rotation[row][1] * y +
            rotation[row][2] * z + world.m_Translate.components[row];
    for (unsigned i = 0; i < m_uiRangeCount; ++i)
    {
        auto& range = m_pRanges[i];
        range.m_fWorldNear = range.m_fNearPlane * world.m_fScale;
        range.m_fWorldFar = range.m_fFarPlane * world.m_fScale;
    }
}

// @fnv 0x00a97910
int NiRangeLODData::GetLODLevel(const NiCamera* camera, NiLODNode*) const
{
    const auto& world = camera->m_kWorld;
    const auto& rotation = world.m_Rotate.m_pEntry;
    const float x = m_kWorldCenter.x - world.m_Translate.x;
    const float y = m_kWorldCenter.y - world.m_Translate.y;
    const float z = m_kWorldCenter.z - world.m_Translate.z;
    const float projection = rotation[1][0] * y + rotation[0][0] * x + rotation[2][0] * z;
    const float distance = std::fabs(projection * camera->m_fLODAdjust);
    for (unsigned i = 0; i < m_uiRangeCount; ++i)
        if (m_pRanges[i].m_fWorldNear <= distance && distance < m_pRanges[i].m_fWorldFar)
            return static_cast<int>(i);
    return -1;
}
