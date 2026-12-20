#include "fnv_native_stream_bytes.h"
#include "fnv_native_nistream.h"
#include "fnv_native_allocator.h"
#include "../../../../include/NiScreenLODData.h"
#include "../../../../include/NiLODNode.h"
#include "../../../../include/NiCamera.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiViewerStrings.h"

#include <climits>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>

// @fnv 0x00fb6390
const NiRTTI NiScreenLODData::ms_RTTI("NiScreenLODData", &NiLODData::ms_RTTI);

// @fnv 0x00a95cb0
const NiRTTI* NiScreenLODData::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a95cc0
NiScreenLODData::NiScreenLODData() : m_uiProportionCount(0), m_pfProportions(nullptr)
{
    m_kBound.m_kCenter.x = m_kBound.m_kCenter.y = m_kBound.m_kCenter.z = 0.f;
    m_kWorldBound.m_kCenter = m_kBound.m_kCenter;
    m_kBound.m_fRadius = m_kWorldBound.m_fRadius = 0.f;
}

// PC 0x00a95d20 is the scalar deleting destructor.
NiScreenLODData::~NiScreenLODData()
{
    _NiFree_00aa10f0(m_pfProportions);
}

// @fnv 0x00a95f20
NiObject* __cdecl NiScreenLODData::CreateObject() { return new NiScreenLODData; }

// @fnv 0x00a95d60
void NiScreenLODData::SetNumProportions(unsigned count)
{
    if (count == m_uiProportionCount)
        return;
    if (count > UINT_MAX / sizeof(float))
        throw std::length_error("LOD proportion size overflow");
    float* values = nullptr;
    if (count)
    {
        values = static_cast<float*>(_NiMalloc_00aa1070(count * sizeof(float)));
        if (!values)
            throw std::bad_alloc();
        const unsigned kept = count < m_uiProportionCount ? count : m_uiProportionCount;
        if (kept)
            std::memcpy(values, m_pfProportions, kept * sizeof(float));
    }
    _NiFree_00aa10f0(m_pfProportions);
    m_pfProportions = values;
    m_uiProportionCount = count;
}

// @fnv 0x00a95c80
int NiScreenLODData::GetLODIndex(int index) const
{
    if (index < 0)
        return 0;
    const int count = static_cast<int>(m_uiProportionCount);
    return index < count ? index : count;
}

// @fnv 0x00a95de0
int NiScreenLODData::GetLODLevel(const NiCamera* camera, NiLODNode*) const
{
    const auto& eye = camera->m_kWorld.m_Translate;
    const auto& center = m_kWorldBound.m_kCenter;
    const float x = center.x - eye.x, y = center.y - eye.y, z = center.z - eye.z;
    const float distance = std::sqrt(x * x + y * y + z * z);
    const float radius = m_kWorldBound.m_fRadius;
    if (distance < radius || distance <= 1.e-6f)
        return 0;
    const auto& view = camera->m_kViewFrustum;
    const float ratio = view.ortho ? radius : radius / distance;
    const float width = static_cast<float>(2.0 / (view.right - view.left));
    const float height = static_cast<float>(2.0 / (view.top - view.bottom));
    const float projected = (width > height ? width : height) * ratio * camera->m_fLODAdjust;
    for (unsigned i = 0; i < m_uiProportionCount; ++i)
        if (m_pfProportions[i] <= projected)
            return static_cast<int>(i);
    return static_cast<int>(m_uiProportionCount);
}

// @fnv 0x00a95fb0
void NiScreenLODData::ComputeBound(NiLODNode* node)
{
    node->UpdateChildrenWorldData();
    m_kWorldBound.m_fRadius = 0.f;
    for (unsigned i = 0; i < node->m_kChildren.m_usSize; ++i)
        if (auto* child = node->m_kChildren.m_pBase[i].m_pObject)
            m_kWorldBound.Merge(&child->GetBoundingVolume());
    NiTransform inverse;
    node->m_kWorld.CalculateInverse(inverse);
    m_kBound.Update(m_kWorldBound, inverse);
}

// @fnv 0x00a961a0
void NiScreenLODData::UpdateWorldData(NiLODNode* node)
{
    if (m_kBound.m_fRadius == 0.f)
        ComputeBound(node);
    else
        m_kWorldBound.Update(m_kBound, node->m_kWorld);
}

// @fnv 0x00a95f40
NiLODData* NiScreenLODData::Duplicate()
{
    auto copy = std::make_unique<NiScreenLODData>();
    // Both PC copy paths leave the world sphere at its constructor defaults.
    copy->m_kBound.m_kCenter = m_kBound.m_kCenter;
    copy->m_kBound.m_fRadius = m_kBound.m_fRadius;
    copy->SetNumProportions(m_uiProportionCount);
    if (m_uiProportionCount)
        std::memcpy(copy->m_pfProportions, m_pfProportions, m_uiProportionCount * sizeof(float));
    return copy.release();
}

// @fnv 0x00a96030
NiObject* NiScreenLODData::MakeClone(CloningProcess&) { return Duplicate(); }

// @fnv 0x00a96130
bool NiScreenLODData::IsEqual(NiObject* object) const
{
    const auto* other = static_cast<const NiScreenLODData*>(object);
    if (!(m_kBound == other->m_kBound) || !(m_kWorldBound == other->m_kWorldBound) ||
        m_uiProportionCount != other->m_uiProportionCount)
        return false;
    for (unsigned i = 0; i < m_uiProportionCount; ++i)
        if (m_pfProportions[i] != other->m_pfProportions[i])
            return false;
    return true;
}

// @fnv 0x00a95ca0
void NiScreenLODData::LinkObject(NiStream& stream)
{
    NiLODData::LinkObject(stream);
}

// @fnv 0x00a961d0
void NiScreenLODData::LoadBinary(NiStream& stream)
{
    NiLODData::LoadBinary(stream);
    for (auto* bound : {&m_kBound, &m_kWorldBound})
    {
        FnvStartup::ReadStreamValue(stream, bound->m_kCenter.x);
        FnvStartup::ReadStreamValue(stream, bound->m_kCenter.y);
        FnvStartup::ReadStreamValue(stream, bound->m_kCenter.z);
        FnvStartup::ReadStreamValue(stream, bound->m_fRadius);
    }
    unsigned count;
    FnvStartup::ReadStreamValue(stream, count);
    if (count > FnvNif::RemainingBlockBytes(stream) / sizeof(float))
        throw std::length_error("Invalid NIF screen LOD proportion count");
    SetNumProportions(count);
    for (unsigned i = 0; i < count; ++i)
        FnvStartup::ReadStreamValue(stream, m_pfProportions[i]);
}

// @fnv 0x00a960a0
void NiScreenLODData::SaveBinary(NiStream& stream)
{
    NiLODData::SaveBinary(stream);
    for (const auto* bound : {&m_kBound, &m_kWorldBound})
    {
        FnvStartup::WriteStreamValue(stream, bound->m_kCenter.x);
        FnvStartup::WriteStreamValue(stream, bound->m_kCenter.y);
        FnvStartup::WriteStreamValue(stream, bound->m_kCenter.z);
        FnvStartup::WriteStreamValue(stream, bound->m_fRadius);
    }
    FnvStartup::WriteStreamValue(stream, m_uiProportionCount);
    for (unsigned i = 0; i < m_uiProportionCount; ++i)
        FnvStartup::WriteStreamValue(stream, m_pfProportions[i]);
}

// @fnv 0x00a96270
void NiScreenLODData::GetViewerStrings(NiViewerStringsArray* strings)
{
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    AppendViewerString(*strings, m_kBound.GetViewerString_00a7fb20("Bound"));
    AppendViewerString(*strings, m_kWorldBound.GetViewerString_00a7fb20("World Bound"));
    for (unsigned i = 0; i < m_uiProportionCount; ++i)
    {
        auto* line = static_cast<char*>(_NiMalloc_00aa1070(128));
        if (!line)
            throw std::bad_alloc();
        sprintf_s(line, 128, "Proportion[%d] = %g", static_cast<int>(i), m_pfProportions[i]);
        AppendViewerString(*strings, line);
    }
}
