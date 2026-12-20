#pragma once

#include <stddef.h>
#include "NiNode.h"

// m_kChildRevID's type: NiTPrimitiveArray<unsigned int> (RTTI vftable 0x0101a3ac) over
// NiTArray<unsigned int,NiTMallocInterface<unsigned int> > (vftable 0x0101a3a4); NiSwitchNode's constructor (0x00a94360)
// stores both, its destructor (0x00a94400) the base one before NiFree(m_pBase). The NiSwitchNode / NiLODNode units
// inline GetSize / GetAt (Gamebryo NiTArray.inl) and call RemoveAt out of line: member specializations here.
#include "NiTMallocInterface.h"
#include "NiTPrimitiveArray.h"

template <> inline unsigned int NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::GetSize() const
{
    return m_usSize;
}
template <> inline unsigned int& NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::GetAt(unsigned int uiIndex)
{
    return m_pBase[uiIndex];
}
template <>
inline const unsigned int& NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::GetAt(unsigned int uiIndex) const
{
    return m_pBase[uiIndex];
}
template <> unsigned int NiTArray<unsigned int, NiTMallocInterface<unsigned int> >::RemoveAt(unsigned int uiIndex);

// pdb: class NiSwitchNode, size 0xf0 (here 0xcc), bases: NiNode, 5 members
class NiSwitchNode : public NiNode
{
  public:
    NiSwitchNode();
    static NiObject* __cdecl CreateObject();
    NiObject* MakeClone(CloningProcess& process) override;
    void CopySwitchMembers(NiSwitchNode* target, CloningProcess& process);
    void LoadBinary(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void UpdateControllers(NiUpdateData& data) override;
    void UpdateDownwardPass(NiUpdateData& data, unsigned flags) override;
    void UpdateSelectedDownwardPass(NiUpdateData& data, unsigned flags) override;
    void UpdateRigidDownwardPass(NiUpdateData& data, unsigned flags) override;
    void UpdateWorldBound() override;
    void OnVisible(NiCullingProcess& culler) override;
    NiAVObject* GetActiveChild() const;
    void AttachChildInAvailableSlot(NiAVObject* child, bool firstAvailable) override;
    void RemoveObject2(NiAVObject* child, NiAVObject** removed) override;
    void RemoveNthObject2(unsigned index, NiAVObject** removed) override;
    void ReplaceNthObject2(unsigned index, NiAVObject* child, NiAVObject** removed) override;
    const NiRTTI* GetRTTI() const override;
    // no user-declared destructor: the implicit one (deleting form 0x00a94400, inlined in ~NiLODNode 0x00a99470)
    // stores no NiSwitchNode vftable, only m_kChildRevID's NiTArray one, then calls ~NiNode

    bool IsEqual(NiObject* object) const override;

    // flags: bit 0 update only the active child, bit 1 update controllers
    union
    {
        unsigned short m_usFlags;
        struct
        {
            char m_0ac;
            char m_0ad;
        };
    };
    union
    {
        unsigned short unkAE;
        struct
        {
            char m_0ae;
            char m_0af;
        };
    };
    union
    {
        int m_iIndex;
        void* m_0b0;
    };
    float m_fSavedTime;                             // 0xb4
    unsigned int m_uiRevID;                         // 0xb8
    NiTPrimitiveArray<unsigned int> m_kChildRevID;  // 0xbc; NiSwitchNode is 0xcc (operator new(0xcc) at 0x00a94500, 0x00a94550)

  private:
    void ResetChildRevision(unsigned index);
    void UpdateActiveChild(NiUpdateData& data, unsigned flags, bool rigid);
    void FinishChildRemoval(const NiPointer<NiAVObject>& child, NiAVObject** removed);
};
FNV_NI_LAYOUT_CHECK(NiSwitchNode_active_index_check, offsetof(NiSwitchNode, m_iIndex), 0xb0, 0xf0);

#ifndef _WIN64   // a 32-bit layout (4-byte pointers): checked on 32-bit builds
typedef char NiSwitchNode_child_rev_id_offset_check[(offsetof(NiSwitchNode, m_kChildRevID) == 0xBC) ? 1 : -1];
typedef char NiSwitchNode_size_check[(sizeof(NiSwitchNode) == 0xCC) ? 1 : -1];
#endif
