// gamebryo2.2/corelibs/nimain/ninode.cpp: NiNode, ChildNode, ChildArray, NiPointLight and more (37 functions)

#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiBinaryStream.h"
#include "../../../../include/NiObject.h"
#include "../../../../include/NiPointer.h"
#include "../../../../include/NiTArray.h"
#include "../../../../include/NiMemObject.h"
#include "../../../../include/BGSDecalNode.h"
#include "../../../../include/BSBlastNode.h"
#include "../../../../include/BSNiNode.h"
#include "../../../../include/BSRangeNode.h"
#include "../../../../include/MemoryManager.h"
#include "../../../../include/NiPointLight.h"
#include "../../../../include/NiPropertyState.h"
#include "../../../../include/NiUpdateData.h"
#include "../../../../include/NiRefObject.h"
#include "../../../../include/NiPoint3.h"
#include "../../../../include/NiBound.h"
#include "../../../../include/NiStream.h"

// Supporting declarations formerly supplied by ninode_packet_decls.h.

extern MemoryManager g_memoryManager;
#include <new>

// Accessors for fields kept opaque by the shared stream declaration.
inline unsigned int NiStream::GetFileVersion() const
{
    return *reinterpret_cast<const unsigned int*>(reinterpret_cast<const char*>(this) + 0xd8);
}

inline NiBinaryStream* NiStream::GetBinaryStream()
{
    return *reinterpret_cast<NiBinaryStream**>(reinterpret_cast<char*>(this) + 0x250);
}

class NiNode;
class NiAVObject;
class NiFixedString;
class NiCullingProcess;
class NiBound;
__declspec(dllimport) long __stdcall InterlockedIncrement(volatile long*);
__declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
inline void NiRefObject::IncRefCount()
{
    InterlockedIncrement((volatile long*)&m_uiRefCount);
}
__forceinline void NiRefObject::DecRefCount()
{
    if (InterlockedDecrement((volatile long*)&m_uiRefCount) == 0)
        DeleteThis();
}

// Searches this node's children recursively for an object matching name, returning the first match or null.
// @fnv 0x00a5e560
// pdb: NiNode::GetObjectByName | NiNode.obj | retail, upstream name already matches, high
// pdb params: kName
// pdb locals: pkObject, i, pkChild
NiAVObject* NiNode::GetObjectByName(const NiFixedString& kName) const
{
    NiAVObject* result = NiAVObject::GetObjectByName(kName);
    if (result)
        return result;
    for (unsigned int i = 0; i < m_kChildren.m_usSize; ++i)
    {
        NiAVObject* child = m_kChildren.m_pBase[i].m_pObject;
        if (child)
        {
            result = child->GetObjectByName(kName);
            if (result)
                return result;
        }
    }
    return 0;
}

// 00a5dc80: NiNode::CopyMemberData is shared with the scene library in fnv_native_node.inl.

#pragma optimize("", off)
// Stores the dimmer and updates the revision ID.
// @fnv 0x0050dd20
// src: XBOX_PDB 0x0050dd20
// pdb: NiLight::SetDimmer | TESLight.obj | debug, upstream name already matches, high
// pdb params: fDimmer
void NiPointLight::NiLight_SetDimmer(float fDimmer)
{
    m_fDimmer = fDimmer;
    FUN_004bc2c0();
}
#pragma optimize("", on)

struct BSTempEffect;
struct NiCullingProcess;

struct BSFadeNode;
struct BSMultiBoundNode;
struct BSResizableTriShape;
struct BSSegmentedTriShape;
struct NiCullingProcess;
struct NiGeometry;
struct NiLines;
struct NiParticles;
struct NiTriBasedGeom;
struct NiTriShape;
struct NiTriStrips;
struct NiVisibleArray;
struct bhkBlendCollisionObject;
struct bhkLimitedHingeConstraint;
struct bhkNiCollisionObject;
struct bhkRigidBody;

// PC 0x00a5dbe0: NiNode::OnVisible lives in fnv_native_scene_updates.inl.

// PC 00a5dce0: NiNode::ProcessClone in fnv_native_scene_stream.cpp.
class BSTempEffect;
class NiCullingProcess;
// PC 00a5dd40: NiNode::LoadBinary in fnv_native_node_stream.inl.

void __fastcall UpdateFields_00c5faa0(void* pThis);

#include "../../../../include/NiMemObject.h"

// Calls FUN_00a5e930 on pThis, then frees pThis with NiMemObject::operator delete when flags has bit 0 set, and returns pThis.
// @fnv 0x00a5ece0
void* __fastcall FUN_00a5ece0(void* pThis, int, unsigned int flags)
{
    UpdateFields_00c5faa0(pThis);
    if (flags & 1)
    {
        NiMemObject::operator delete(pThis, 0xAC);
    }
    return pThis;
}

__declspec(dllimport) long __stdcall InterlockedDecrement(volatile long*);
// 00a5d8a0 / 00a5d8f0: NiNode removal wrappers in fnv_native_node.inl.

// PC 00a5dc30: NiNode::PurgeRendererData in fnv_native_scene_updates.inl.

// 00a5e280: NiNode::UpdateControllers lives with the other passes in fnv_native_scene_updates.inl.

namespace fnv_00a5e5b0 {
struct ChildStub
{
    virtual void V00();
    virtual void V01();
    virtual void V02();
    virtual void V03();
    virtual void V04();
    virtual void V05();
    virtual void V06();
    virtual void V07();
    virtual void V08();
    virtual void V09();
    virtual void V10();
    virtual void V11();
    virtual void V12();
    virtual void V13();
    virtual void V14();
    virtual void V15();
    virtual void V16();
    virtual void V17();
    virtual void V18();
    virtual void V19();
    virtual void V20();
    virtual void RegisterStreamables(NiStream& kStream);
};
struct BaseStub
{
    bool FUN_00a59f00(NiStream&);
};

// Calls FUN_00a59f00 on the node, then registers streamables for each of its child pointers, returning false if the base call fails.
// @fnv 0x00a5e5b0
// pdb: NiNode::RegisterStreamables | NiNode.obj | retail, vtable slot, high
// pdb params: kStream
// pdb locals: i, pkChild
bool __fastcall RegisterChildStreamables(NiNode* node, int, NiStream& kStream)
{
    if (!((BaseStub*)node)->FUN_00a59f00(kStream))
        return false;
    for (unsigned int i = 0; i < *(unsigned short*)((char*)node + 0xa6); i++)
    {
        ChildStub* c = (*(ChildStub***)((char*)node + 0xa0))[i];
        if (c)
            c->RegisterStreamables(kStream);
    }
    return true;
}
}  // namespace fnv_00a5e5b0

// 00a93ea0: NiNode::ReplaceNthObject dispatches slot 61 in fnv_native_node.inl.

struct StandInPt3
{
    float x, y, z;
    StandInPt3()
    {}
    StandInPt3(float fx, float fy, float afDepth) : x(fx), y(fy), z(afDepth)
    {}
    StandInPt3 operator+(const StandInPt3& p) const
    {
        return StandInPt3(x + p.x, y + p.y, z + p.z);
    }
    StandInPt3 operator-(const StandInPt3& p) const
    {
        return StandInPt3(x - p.x, y - p.y, z - p.z);
    }
    StandInPt3 operator/(float s) const
    {
        float inv = 1.0f / s;
        return StandInPt3(x * inv, y * inv, z * inv);
    }
};

// NiMatrix3::operator*(const NiPoint3&) const, inlined here over this unit's StandInPt3.
struct NiMatrix3_StandInPt3View : public NiMatrix3
{
    StandInPt3 operator*(const StandInPt3& p) const
    {
        return StandInPt3(m_pEntry[0][0] * p.x + m_pEntry[0][1] * p.y + m_pEntry[0][2] * p.z,
                          m_pEntry[1][0] * p.x + m_pEntry[1][1] * p.y + m_pEntry[1][2] * p.z,
                          m_pEntry[2][0] * p.x + m_pEntry[2][1] * p.y + m_pEntry[2][2] * p.z);
    }
};

inline StandInPt3 operator*(const StandInPt3& p, const NiMatrix3& m)
{
    return StandInPt3(p.x * m.m_pEntry[0][0] + p.y * m.m_pEntry[1][0] + p.z * m.m_pEntry[2][0],
                      p.x * m.m_pEntry[0][1] + p.y * m.m_pEntry[1][1] + p.z * m.m_pEntry[2][1],
                      p.x * m.m_pEntry[0][2] + p.y * m.m_pEntry[1][2] + p.z * m.m_pEntry[2][2]);
}

struct StandInNode
{
    virtual void v00();
    virtual void v01();
    virtual void v02();
    virtual void v03();
    virtual void v04();
    virtual void v05();
    virtual void v06();
    virtual void v07();
    virtual void v08();
    virtual void v09();
    virtual void v10();
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void v21();
    virtual void v22();
    virtual void v23();
    virtual void v24();
    virtual void v25();
    virtual void v26();
    virtual void v27();
    virtual void v28();
    virtual void v29();
    virtual void v30();
    virtual void v31();
    virtual void v32();
    virtual void v33();
    virtual void v34();
    virtual void v35();
    virtual void ApplyTransform(const NiMatrix3& kMat, const StandInPt3& kTrn, bool bOnLeft);
    char pad04[0x30];
    NiMatrix3 m_kOrientation;
    StandInPt3 m_kTranslation;
    float m_fScale;
    char pad68[0x38];
    StandInNode** m_children;
    unsigned short m_usCapacity;
    unsigned short m_usArraySize;
    void ApplyTransformToChildren(const NiMatrix3& kMat, const StandInPt3& kTrn, bool bOnLeft);
};

// Applies a transform to each child node, composing the matrix and translation with this node's own when bOnLeft is set.
// @fnv 0x00a5d940
// pdb: NiNode::ApplyTransform | NiNode.obj | retail, vtable slot, high
// pdb params: kMat, kTrn, bOnLeft
// pdb locals: pkChild, i, kM1, kT1
void StandInNode::ApplyTransformToChildren(const NiMatrix3& kMat, const StandInPt3& kTrn, bool bOnLeft)
{
    StandInNode* pkChild;
    unsigned int i;
    if (bOnLeft)
    {
        NiMatrix3 kM1 = m_kOrientation.TransposeTimes(kMat * m_kOrientation);
        StandInPt3 kT1 = (((const NiMatrix3_StandInPt3View&)kMat * m_kTranslation + kTrn - m_kTranslation) * m_kOrientation) / m_fScale;
        for (i = 0; i < m_usArraySize; i++)
        {
            pkChild = m_children[i];
            if (pkChild)
                pkChild->ApplyTransform(kM1, kT1, true);
        }
    }
    else
    {
        for (i = 0; i < m_usArraySize; i++)
        {
            pkChild = m_children[i];
            if (pkChild)
                pkChild->ApplyTransform(kMat, kTrn, true);
        }
    }
}

// 00a5ee30, 00a5ebe0, 00a5edc0: typed replacement and insertion live with
// the child-array specializations in fnv_native_node.inl.

// 00a5efa0: NiNode::MakeClone lives with CopyMemberData in fnv_native_node.inl.

// 00a5eb20: child AddFirstEmpty in fnv_native_node.inl.

// 00a5e600: NiNode::IsEqual lives beside NiAVObject::IsEqual in
// fnv_native_scene_stream.cpp; child slots dispatch through NiObject.

class FUN_00a59dc0_shell
{
  public:
    void SetBoundObject(void*);
    void NiGeometry_SetBound(void*);
};

// @fnv 0x00a7fdb0
// src: XBOX_PDB 0x00a7fdb0
// pdb: NiGeometry::SetBound | NiGeometry.obj | debug, upstream name already matches, high
// pdb params: apBound
void FUN_00a59dc0_shell::NiGeometry_SetBound(void* apBound)
{
    SetBoundObject(apBound);
}

inline unsigned int NiBinaryStream::BinaryWrite(const void* pvBuffer, unsigned int uiTotalBytes,
                                                 unsigned int* puiComponentSizes, unsigned int uiNumComponents)
{
    unsigned int uiBytesWritten = m_pfnWrite(this, pvBuffer, uiTotalBytes, puiComponentSizes, uiNumComponents);
    m_uiAbsoluteCurrentPos += uiBytesWritten;
    return uiBytesWritten;
}

template <class T> inline void SaveStreamValue(NiBinaryStream& kStream, const T& kValue)
{
    unsigned int uiSize = sizeof(T);
    kStream.BinaryWrite(&kValue, sizeof(T), &uiSize, 1);
}

class NodeA5E8
{
  public:
    int unk000[0xa0 / 4];
    NiObject** m_ppkChildren;
    unsigned short m_usMaxSize;
    unsigned short m_usSize;

    void FUN_00a5a900(NiStream& kStream);
    void NiNode_SaveBinary(NiStream& kStream);
};

// Saves the node's size, child link IDs, and a terminating zero to the stream after calling the base save routine.
// @fnv 0x00a5e880
// src: XBOX_PDB 0x00a5e880
// pdb: NiNode::SaveBinary | NiNode.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: uiChildrenSize, iListSize, i, pkChild
void NodeA5E8::NiNode_SaveBinary(NiStream& kStream)
{
    FUN_00a5a900(kStream);
    unsigned int ItemUpdateArray = m_usSize;
    SaveStreamValue(*kStream.GetBinaryStream(), ItemUpdateArray);
    for (unsigned int i = 0; i < ItemUpdateArray; i++)
        kStream.SaveLinkID(m_ppkChildren[i]);
    unsigned int uiZero = 0;
    SaveStreamValue(*kStream.GetBinaryStream(), uiZero);
}

// PC 00a5e440: NiNode::SetSelectiveUpdateFlags in fnv_native_scene_updates.inl.

// 00a5e690 / 00a5e780: NiNode removal with retained output in fnv_native_node.inl.

namespace sa5e9d0 {

struct Object;



struct ObjectArray
{
    void FUN_0060bef0(unsigned int uiSize);
};

class Node
{
  public:
    virtual void v00();
    virtual void v04();
    virtual void v08();
    virtual void v0c();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual void v1c();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v2c();
    virtual void v30();
    virtual void v34();
    virtual void v38();
    virtual void v3c();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v4c();
    virtual void v50();
    virtual void v54();
    virtual void v58();
    virtual void v5c();
    virtual void v60();
    virtual void v64();
    virtual void v68();
    virtual void v6c();
    virtual void v70();
    virtual void v74();
    virtual void v78();
    virtual void v7c();
    virtual void v80();
    virtual void v84();
    virtual void v88();
    virtual void v8c();
    virtual void v90();
    virtual void v94();
    virtual void v98();
    virtual void v9c();
    virtual void va0();
    virtual void va4();
    virtual void va8();
    virtual void vac();
    virtual void vb0();
    virtual void vb4();
    virtual void vb8();
    virtual void vbc();
    virtual void vc0();
    virtual void vc4();
    virtual void vc8();
    virtual void vcc();
    virtual void vd0();
    virtual void vd4();
    virtual void vd8();
    virtual void vdc();
    virtual void ve0();
    virtual void ve4();
    virtual void ve8();
    virtual void vec();
    virtual void vf0();
    virtual void vf4();
    virtual void SetAt(unsigned int uiIndex, Object* pkObject);

    int unk004;
    int unk008;
    int unk00c;
    int unk010;
    int unk014;
    int unk018;
    int unk01c;
    int unk020;
    int unk024;
    int unk028;
    int unk02c;
    int unk030;
    int unk034;
    int unk038;
    int unk03c;
    int unk040;
    int unk044;
    int unk048;
    int unk04c;
    int unk050;
    int unk054;
    int unk058;
    int unk05c;
    int unk060;
    int unk064;
    int unk068;
    int unk06c;
    int unk070;
    int unk074;
    int unk078;
    int unk07c;
    int unk080;
    int unk084;
    int unk088;
    int unk08c;
    int unk090;
    int unk094;
    int unk098;
    ObjectArray m_kChildList;

    void ReadFromStream(NiStream* pkStream);
    void ReadChildListFromStream(NiStream* kStream);
};

// Reads the child object count and objects from pkStream, then reads and discards uiEffects objects based on m_uiFileVersion.
// @fnv 0x00a5e9d0
// pdb: NiNode::LinkObject | NiNode.obj | retail, vtable slot, high
// pdb params: kStream
// pdb locals: uiSize, i, pkChild
void Node::ReadChildListFromStream(NiStream* kStream)
{
    ReadFromStream(kStream);
    unsigned int ItemUpdateArray = kStream->GetLinkID();
    if (ItemUpdateArray)
    {
        m_kChildList.FUN_0060bef0(ItemUpdateArray);
        for (unsigned int i = 0; i < ItemUpdateArray; i++)
        {
            Object* pkChild = reinterpret_cast<Object*>(kStream->GetLoadedObject());
            SetAt(i, pkChild);
        }
    }
    unsigned int uiEffects = kStream->GetLinkID();
    if (kStream->GetFileVersion() < 0x4010008)
    {
        while (uiEffects--)
            kStream->GetLoadedObject();
    }
    else
    {
        while (uiEffects--)
            kStream->GetLoadedObject();
    }
}

}

// 00a5ed10: NiNode::AttachChildInAvailableSlot in fnv_native_node.inl.
