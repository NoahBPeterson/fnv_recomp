#pragma once

#include "NiTimeController.h"

class Node_cls;
class ArrA;
class ArrB;
// PC 00a54110 and 00a543b0: pointer array, allocated slots, occupied slots.
// Bones are borrowed scene links, not refcounted members of the controller.
struct LinkSet
{
    NiObject** data = nullptr;
    unsigned int capacity = 0;
    unsigned int count = 0;
    static void* operator new(size_t bytes);
    static void operator delete(void* memory) noexcept;
    LinkSet() = default;
    LinkSet(const LinkSet&) = delete;
    LinkSet& operator=(const LinkSet&) = delete;
    ~LinkSet();
    void Append(NiObject* bone);
};

// pdb: class NiBSBoneLODController, size 0x4c, bases: NiTimeController, 3 members
class NiBSBoneLODController : public NiTimeController
{
public:
    struct SubObj
    {
        SubObj() = default;
        SubObj(const SubObj&) = delete;
        SubObj& operator=(const SubObj&) = delete;
        virtual ~SubObj();
        LinkSet** data = nullptr;
        unsigned short capacity = 0;
        unsigned short high = 0;
        unsigned short used = 0;
        unsigned short grow = 1;

        void Resize(unsigned n);
        void SetAt(unsigned index, LinkSet* group);
        void SetAtGrow(unsigned index, LinkSet* group);
    };

    NiBSBoneLODController();
    ~NiBSBoneLODController() override;
    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void CopyMemberData(NiBSBoneLODController* dest, CloningProcess& process);
    void ProcessClone(CloningProcess& process) override;
    using NiTimeController::Update;
    // PC slot 37 points at 004534f0: this controller is driven by SetBoneLOD.
    void Update(NiUpdateData&) override {}
    // PC table slot 45 (0047c850): returns a zero byte, no arguments.
    virtual bool vf45() const { return false; }

    static void FindBoneRootNodes(NiNode* node, LinkSet& roots);
    static bool ProcessScene(NiNode* root);
    void UpdateMaxValue(Node_cls* a, ArrA* b, unsigned int* out);
    int GetBoneLOD() const { return m_iLOD; }
    int GetLODCount() const { return static_cast<int>(m_uiNumLODs); }
    void CleanUp();
    void NiBSBoneLODController_CollectMarkedBones(Node_cls* pkBone, ArrA* kBoneToLOD, ArrB* kUsedLODs);
    bool SetBoneLOD(int lod);
    bool InitializeData_00c52d80(Node_cls* pkBoneRoot);
    bool TargetIsRequiredType() const override;
    bool IsEqual(NiObject* other) const override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    void PostLinkObject(NiStream& stream) override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    bool ProcessEntries_00c53cf0();

    int m_iLOD; // src: XBOX_RETAIL_PDB +0x34 (old: m_34)
    unsigned int m_uiNumLODs; // src: XBOX_RETAIL_PDB +0x38 (old: f38)
    SubObj m_kBoneArray; // src: XBOX_RETAIL_PDB +0x3c (old: sub)
};

NiObject* __cdecl NiBSBoneLODController_CreateObject();
