#pragma once

#include "NiTimeController.h"

class Node_cls;
class ArrA;
class ArrB;
// PC 00a54110 and 00a543b0: pointer array, allocated slots, occupied slots.
// Bones are borrowed scene links, not refcounted members of the controller.
struct LinkSet
{
    NiObject** data;
    unsigned int capacity;
    unsigned int count;
    static void* operator new(size_t bytes);
    LinkSet() = default;
    explicit LinkSet(int n);
    void FUN_00a54110(int);
    void AppendLinkID(unsigned int* p);
};
class NiTPrimitiveArray_unsigned_int;

// pdb: class NiBSBoneLODController, size 0x4c, bases: NiTimeController, 3 members
class NiBSBoneLODController : public NiTimeController
{
public:
    struct SubObj
    {
        virtual ~SubObj();
        LinkSet** data;
        unsigned short capacity;
        unsigned short high;
        unsigned short used;
        unsigned short grow;

        void FUN_00a90180(unsigned int n);
        void FUN_00ba3aa0(unsigned int idx, LinkSet* const& p);
    };

    virtual void vf45();

    void UpdateMaxValue(Node_cls* a, ArrA* b, unsigned int* out);
    int GetBoneLOD() const { return m_iLOD; }
    int GetLODCount() const { return static_cast<int>(m_uiNumLODs); }
    void NiBSBoneLODController_CleanUp();
    void NiBSBoneLODController_CollectMarkedBones(Node_cls* pkBone, ArrA* kBoneToLOD, ArrB* kUsedLODs);
    bool SetBoneLOD(int lod);
    bool InitializeData_00c52d80(Node_cls* pkBoneRoot);
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    void PostLinkObject(NiStream& stream) override;
    void __thiscall NiBSBoneLODController_GetViewerStrings(NiTPrimitiveArray_unsigned_int* array);
    bool ProcessEntries_00c53cf0();

    int m_iLOD; // src: XBOX_RETAIL_PDB +0x34 (old: m_34)
    unsigned int m_uiNumLODs; // src: XBOX_RETAIL_PDB +0x38 (old: f38)
    SubObj m_kBoneArray; // src: XBOX_RETAIL_PDB +0x3c (old: sub)
};
