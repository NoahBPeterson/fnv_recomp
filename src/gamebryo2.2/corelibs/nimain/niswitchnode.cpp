#define FNV64_NITARRAY_INLINE_BODIES
#define FNV64_NIPOINTER_INLINE_BODIES
#include "fnv_native_tes_array.inl"
#include "fnv_native_stream_bytes.h"
#include "../../../../include/NiSceneTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiDefaultBound.h"
#include "../../../../include/NiSwitchNode.h"


// src/gamebryo2.2/corelibs/nimain/niswitchnode.cpp - unit created 2026-10-16 from the whole-binary attribution (360 source path: d:/_fallout3/platforms/common/code/gamebryo2.2/corelibs/nimain/niswitchnode.cpp).
// Functions are listed by their @fnv annotations; compile flags inferred from the PC code.

// @fnv 0x00a943f0
// src: COMMUNITY 0x00a943f0
const NiRTTI* NiSwitchNode::GetRTTI() const
{
    return &NiSceneTypes::SwitchNode;
}


// PC compares only the active index and the update-only-active bit.
// @fnv 0x00a94000
// src: XBOX_PDB 0x00a94000
// pdb: NiSwitchNode::IsEqual | NiSwitchNode.obj | retail, object-file run extension, low
// pdb note: debug build links it to NiSwitchNode::SetAt
// pdb params: pkObject
// pdb locals: pkSwitch
bool NiSwitchNode::IsEqual(NiObject* object) const
{
    if (!NiNode::IsEqual(object))
        return false;
    const auto* other = static_cast<const NiSwitchNode*>(object);
    return m_iIndex == other->m_iIndex && ((m_usFlags ^ other->m_usFlags) & 1u) == 0;
}

// @fnv 0x00a93c00
void NiSwitchNode::CopySwitchMembers(NiSwitchNode* target, CloningProcess& process)
{
    NiNode::CopyMemberData(target, process);
    target->m_usFlags = m_usFlags;
    target->m_iIndex = m_iIndex;
}

// @fnv 0x00a94300
void NiSwitchNode::UpdateControllers(NiUpdateData& data)
{
    if (!(m_usFlags & 1))
        return NiNode::UpdateControllers(data);
    if (m_iIndex >= 0)
    {
        UpdateTimeControllers(data, true);
        if (auto* child = m_kChildren.m_pBase[m_iIndex].m_pObject)
            child->UpdateControllers(data);
    }
}

// @fnv 0x00a94500
NiObject* NiSwitchNode::MakeClone(CloningProcess& process)
{
    auto* copy = new NiSwitchNode;
    CopySwitchMembers(copy, process);
    return copy;
}

// Revision array calls 0x0096ad30 at 0x00a94488 and 0x00a944d3.
// PC shrinks the effective count only for occupied slots that are dropped.
// The same four-byte element path is used by switch-node child revisions.
template <>
void NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::SetSize(unsigned int capacity)
{
    if (capacity == m_usMaxSize)
        return;

    if (capacity < m_usSize)
    {
        for (unsigned i = capacity; i < m_usSize; ++i)
        {
            if (m_pBase[i])
            {
                m_pBase[i] = 0;
                --m_usESize;
            }
        }
        m_usSize = static_cast<unsigned short>(capacity);
    }

    unsigned* old = m_pBase;
    m_usMaxSize = static_cast<unsigned short>(capacity);
    m_pBase = NiTMallocInterface<unsigned>::Allocate(m_usMaxSize);
    for (unsigned i = 0; i < m_usSize; ++i)
        m_pBase[i] = old[i];
    NiTMallocInterface<unsigned>::Deallocate(old);
}

// The PC folds this 32-bit revision-array operation with other 4-byte
// element instantiations at 00a93c50. These are counters, not pointers.
template <> unsigned int NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::RemoveAt(unsigned int index)
{
    if (index >= m_usSize)
        return 0;
    const unsigned old = m_pBase[index];
    m_pBase[index] = 0;
    if (old)
        --m_usESize;
    if (index + 1 == m_usSize)
        --m_usSize;
    return old;
}

void NiSwitchNode::ResetChildRevision(unsigned index)
{
    m_uiRevID = 1;
    auto& revisions = m_kChildRevID;
    if (index >= 0xffffu)
        return;
    if (index >= revisions.m_usMaxSize)
    {
        const unsigned size = index + revisions.m_usGrowBy;
        revisions.SetSize(size < 0xffffu ? size : 0xffffu);
    }
    revisions.SetAt(index, 0u);
}

// @fnv 0x00a944a0
void NiSwitchNode::ReplaceNthObject2(unsigned index, NiAVObject* child, NiAVObject** removed)
{
    ResetChildRevision(index);
    NiNode::ReplaceNthObject2(index, child, removed);
}

void NiSwitchNode::FinishChildRemoval(const NiPointer<NiAVObject>& child, NiAVObject** removed)
{
    if (m_iIndex >= 0 && (static_cast<unsigned>(m_iIndex) >= m_kChildren.m_usSize ||
        !m_kChildren.m_pBase[m_iIndex].m_pObject))
        m_iIndex = -1;
    AssignChildResult(removed, child);
}

// @fnv 0x00a93ca0
void NiSwitchNode::RemoveObject2(NiAVObject* child, NiAVObject** removed)
{
    m_uiRevID = 1;
    for (unsigned index = 0; index < m_kChildren.m_usSize; ++index)
        if (m_kChildren.m_pBase[index].m_pObject == child)
        {
            m_kChildRevID.RemoveAt(index);
            break;
        }
    NiPointer<NiAVObject> result;
    NiNode::RemoveObject2(child, &result.m_pObject);
    FinishChildRemoval(result, removed);
}

// @fnv 0x00a93dd0
void NiSwitchNode::RemoveNthObject2(unsigned index, NiAVObject** removed)
{
    m_uiRevID = 1;
    if (index < m_kChildren.m_usSize)
        m_kChildRevID.RemoveAt(index);
    NiPointer<NiAVObject> result;
    NiNode::RemoveNthObject2(index, &result.m_pObject);
    FinishChildRemoval(result, removed);
}

// @fnv 0x00a93ef0
void NiSwitchNode::OnVisible(NiCullingProcess& culler)
{
    const int index = m_iIndex;
    if (index < 0)
        return;
    auto* child = m_kChildren.m_pBase[index].m_pObject;
    if (!child)
        return;
    if (m_kChildRevID.m_pBase[index] != m_uiRevID)
    {
        m_kChildRevID.SetAt(index, m_uiRevID);
        NiUpdateData update(m_fSavedTime, (m_usFlags & 2) != 0, false);
        child->UpdateDownwardPass(update, 0);
    }
    child->Cull(culler);
}

static void CopySwitchBound(NiSwitchNode& node, const NiAVObject& child)
{
    const auto* bound = reinterpret_cast<const NiBound*>(child.m_kWorldBound);
    if (!bound)
        bound = &DAT_011f4288;
    auto* dest = reinterpret_cast<NiBound*>(node.m_kWorldBound);
    dest->m_kCenter.x = bound->m_kCenter.x;
    dest->m_kCenter.y = bound->m_kCenter.y;
    dest->m_kCenter.z = bound->m_kCenter.z;
    dest->m_fRadius = bound->m_fRadius;
}

// @fnv 0x00a93f90
void NiSwitchNode::UpdateWorldBound()
{
    if (!(m_usFlags & 1))
        return NiNode::UpdateWorldBound();
    auto* child = m_iIndex < 0 ? nullptr : m_kChildren.m_pBase[m_iIndex].m_pObject;
    if (child)
        CopySwitchBound(*this, *child);
    else
        reinterpret_cast<NiBound*>(m_kWorldBound)->m_fRadius = 0.0f;
}

// @fnv 0x00a94040
void NiSwitchNode::UpdateDownwardPass(NiUpdateData& data, unsigned flags)
{
    if (data.pad1)
        m_usFlags |= 2;
    else
        m_usFlags &= ~2u;
    m_fSavedTime = data.fTime;
    if (!(m_usFlags & 1))
        return NiNode::UpdateDownwardPass(data, flags);

    ++m_uiRevID;
    if (data.pad1)
        UpdateTimeControllers(data, true);
    UpdateWorldData(data);
    if (m_iIndex < 0)
        return;
    if (auto* child = m_kChildren.m_pBase[m_iIndex].m_pObject)
    {
        child->UpdateDownwardPass(data, flags);
        m_kChildRevID.SetAt(m_iIndex, m_uiRevID);
        CopySwitchBound(*this, *child);
    }
}

// The selected and rigid paths always update this switch's world data,
// even if the packet would skip the ordinary NiNode world update.
void NiSwitchNode::UpdateActiveChild(NiUpdateData& data, unsigned flags, bool rigid)
{
    ++m_uiRevID;
    const char saved = data.pad1;
    data.pad1 = static_cast<char>((m_uFlags >> 3) & 1u);
    UpdateTimeControllers(data, true);
    data.pad1 = saved;
    UpdateWorldData(data);
    if (m_iIndex < 0)
        return;
    if (auto* child = m_kChildren.m_pBase[m_iIndex].m_pObject)
    {
        if (child->m_uFlags & 2u)
        {
            if (rigid || (child->m_uFlags & 0x10u))
                child->UpdateRigidDownwardPass(data, flags);
            else
                child->UpdateSelectedDownwardPass(data, flags);
        }
        m_kChildRevID.SetAt(m_iIndex, m_uiRevID);
        CopySwitchBound(*this, *child);
    }
}

// @fnv 0x00a94130
void NiSwitchNode::UpdateSelectedDownwardPass(NiUpdateData& data, unsigned flags)
{
    m_fSavedTime = data.fTime;
    if (m_usFlags & 1)
        UpdateActiveChild(data, flags, false);
    else
        NiNode::UpdateSelectedDownwardPass(data, flags);
}

// NiSwitchNode's implicit scalar deleting destructor is 0x00a94400 (vftable slot 0).
// @fnv 0x00a94360
// pdb: NiSwitchNode::NiSwitchNode | NiSwitchNode.obj | retail, upstream name already matches, high
NiSwitchNode::NiSwitchNode()
    : NiNode(0), m_usFlags(0), m_iIndex(-1), m_fSavedTime(0.0f), m_uiRevID(1), m_kChildRevID(1, 1)
{
    m_usFlags |= 3;
}

// @fnv 0x00a94440
void NiSwitchNode::AttachChildInAvailableSlot(NiAVObject* child, bool firstAvailable)
{
    NiNode::AttachChildInAvailableSlot(child, firstAvailable);
    // Even when a vacant slot is reused the revision array appends.
    ResetChildRevision(m_kChildRevID.m_usSize);
}

// @fnv 0x00a94550
NiObject* __cdecl NiSwitchNode::CreateObject()
{
    return new NiSwitchNode;
}

// @fnv 0x00a94570
void NiSwitchNode::LoadBinary(NiStream& stream)
{
    NiNode::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a000102)
        m_usFlags = (stream.m_usNiAVObjectFlags >> 6) & 0x1ff;
    else
        FnvStartup::ReadStreamValue(stream, m_usFlags);
    FnvStartup::ReadStreamValue(stream, m_iIndex);
    m_usFlags |= 2;
}

// @fnv 0x00a94680
void NiSwitchNode::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiNode::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiSceneTypes::SwitchNode.m_pcName));
    AppendViewerString(*strings, NiGetViewerString_00a7d4d0("m_iIndex", m_iIndex));
    AppendViewerString(*strings, NiGetViewerString("m_bUpdateOnlyActive", (m_usFlags & 1) != 0));
}


// @fnv 0x00a94220
void NiSwitchNode::UpdateRigidDownwardPass(NiUpdateData& data, unsigned flags)
{
    m_fSavedTime = data.fTime;
    if (m_usFlags & 1)
        UpdateActiveChild(data, flags, true);
    else
        NiNode::UpdateRigidDownwardPass(data, flags);
}

// @fnv 0x00a94610
void NiSwitchNode::SaveBinary(NiStream& stream)
{
    NiNode::SaveBinary(stream);
    FnvStartup::WriteStreamValue(stream, m_usFlags);
    FnvStartup::WriteStreamValue(stream, m_iIndex);
}
