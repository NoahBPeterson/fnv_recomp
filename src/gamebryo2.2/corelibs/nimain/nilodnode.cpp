#define FNV64_NITARRAY_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_native_stream_bytes.h"
#include "../../../../include/NiLODNode.h"
#include "../../../../include/NiCullingProcess.h"
#include "../../../../include/NiRangeLODData.h"
#include "../../../../include/NiRTTI.h"
#include "../../../../include/NiSceneTypes.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiViewerStrings.h"

#include <cstring>
#include <memory>

// @fnv 0x00fb6450
const NiRTTI NiLODNode::ms_RTTI("NiLODNode", &NiSceneTypes::SwitchNode);
int NiLODNode::ms_iGlobalLOD = -1; // PC 011abdf4: negative means use the camera.

// PC A99710 and A996A0 both inline these initializers.
NiLODNode::NiLODNode() : m_bLODActive(true)
{
    m_iIndex = 0;
}

// PC A99470; the compiler emits the deleting destructor (A99670).
NiLODNode::~NiLODNode() = default;

// @fnv 0x00a994c0
const NiRTTI* NiLODNode::GetRTTI() const { return &ms_RTTI; }

// @fnv 0x00a99710
NiObject* __cdecl NiLODNode::CreateObject() { return new NiLODNode; }

// @fnv 0x00a99340
void NiLODNode::SetLODData(NiLODData* data)
{
    m_spLODData = data;
}

// @fnv 0x00a99390
void NiLODNode::CopyLODMembers(NiLODNode* target, CloningProcess& process)
{
    NiSwitchNode::CopySwitchMembers(target, process);
    auto* data = m_spLODData.m_pObject;
    target->SetLODData(data ? data->Duplicate() : nullptr);
}

// @fnv 0x00a996a0
NiObject* NiLODNode::MakeClone(CloningProcess& process)
{
    auto copy = std::make_unique<NiLODNode>();
    CopyLODMembers(copy.get(), process);
    return copy.release();
}

// @fnv 0x00a99400
// src: XBOX_PDB 0x00a99400
// pdb: NiLODNode::IsEqual | NiLODNode.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiLODNode::NiLODNode
// pdb params: pkObject
// pdb locals: pkLOD, pkObjectData
bool NiLODNode::IsEqual(NiObject* object) const
{
    if (!NiSwitchNode::IsEqual(object))
        return false;
    const auto* left = m_spLODData.m_pObject;
    auto* right = static_cast<const NiLODNode*>(object)->m_spLODData.m_pObject;
    if (!left || !right)
        return left == right;
    // The PC skips the data comparison when the RTTI pointers differ.
    return left->GetRTTI() != right->GetRTTI() || left->IsEqual(right);
}

// @fnv 0x00a99110
void NiLODNode::UpdateWorldData(NiUpdateData& data)
{
    NiAVObject::UpdateWorldData(data);
    if (auto* lod = m_spLODData.m_pObject)
        lod->UpdateWorldData(this);
}

// @fnv 0x00a99140
void NiLODNode::OnVisible(NiCullingProcess& culler)
{
    if (m_bLODActive && m_spLODData.m_pObject)
    {
        m_iIndex = m_spLODData->GetLODLevel(culler.m_pkCamera, this);
        if (ms_iGlobalLOD >= 0)
            m_iIndex = m_spLODData->GetLODIndex(ms_iGlobalLOD);
        const int count = m_kChildren.m_usSize;
        while (m_iIndex >= 0 && (m_iIndex >= count || !m_kChildren.m_pBase[m_iIndex].m_pObject))
            --m_iIndex;
    }
    NiSwitchNode::OnVisible(culler);
}

// @fnv 0x00a991d0
void NiLODNode::UpdateChildrenWorldData()
{
    NiUpdateData data(m_fSavedTime, (m_usFlags & 2) != 0, false);
    for (unsigned i = 0; i < m_kChildren.m_usSize; ++i)
    {
        auto* child = m_kChildren.m_pBase[i].m_pObject;
        if (child && m_kChildRevID.GetAt(i) != m_uiRevID)
        {
            m_kChildRevID.SetAt(i, m_uiRevID);
            child->UpdateDownwardPass(data, 0);
        }
    }
}

// @fnv 0x00a994d0
void NiLODNode::LoadBinary(NiStream& stream)
{
    NiSwitchNode::LoadBinary(stream);
    if (stream.m_uiNifFileVersion >= 0x0a00010c)
    {
        stream.ReadLinkID();
        return;
    }

    // Before 10.0.1.12 the range data is part of the node record.
    auto ranges = std::make_unique<NiRangeLODData>();
    ranges->m_kCenter.LoadBinary(stream);
    unsigned count;
    FnvStartup::ReadStreamValue(stream, count);
    ranges->SetRangeCount(count);
    for (unsigned i = 0; i < count; ++i)
    {
        auto& range = ranges->m_pRanges[i];
        FnvStartup::ReadStreamValue(stream, range.m_fNearPlane);
        FnvStartup::ReadStreamValue(stream, range.m_fFarPlane);
    }
    SetLODData(ranges.release());
}

// @fnv 0x00a99270
void NiLODNode::LinkObject(NiStream& stream)
{
    NiSwitchNode::LinkObject(stream);
    if (stream.m_uiNifFileVersion >= 0x0a00010c)
        SetLODData(static_cast<NiLODData*>(stream.GetLoadedObject()));
}

// @fnv 0x00a992e0
bool NiLODNode::RegisterStreamables(NiStream& stream)
{
    if (!NiSwitchNode::RegisterStreamables(stream))
        return false;
    if (auto* lod = m_spLODData.m_pObject)
        lod->RegisterStreamables(stream);
    return true;
}

// @fnv 0x00a99310
void NiLODNode::SaveBinary(NiStream& stream)
{
    NiSwitchNode::SaveBinary(stream);
    stream.SaveLinkID(m_spLODData.m_pObject);
}

// @fnv 0x00a99760
void NiLODNode::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiSwitchNode::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_RTTI.m_pcName));
    if (auto* lod = m_spLODData.m_pObject)
        lod->GetViewerStrings(strings);
    else
    {
        // The port's viewer owns every line, including this PC literal.
        constexpr char label[] = "NULL LOD Data";
        auto* line = static_cast<char*>(_NiMalloc_00aa1070(sizeof(label)));
        if (line)
        {
            std::memcpy(line, label, sizeof(label));
            AppendViewerString(*strings, line);
        }
    }
}
