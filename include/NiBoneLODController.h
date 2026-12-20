#pragma once

#include "NiTimeController.h"
#include "NiTPrimitiveSet.h"
#include "NiTPrimitiveArray.h"
#include "NiStream.h"

class NiTriBasedGeom;
class NiSkinInstance;

// Geometry and bone links are borrowed. Only the skin instance is retained.
class GeometrySkinInstancePair
{
public:
    NiTriBasedGeom* m_pkGeom;
    NiPointer<NiSkinInstance> m_spInstance;
};

// pdb: class NiBoneLODController, size 0x68, bases: NiTimeController, 5 members
class NiBoneLODController : public NiTimeController
{
public:
    typedef NiTPrimitiveSet<NiNode*> BoneSet;
    typedef NiTPrimitiveSet<GeometrySkinInstancePair*> SkinInfoSet;

    NiBoneLODController();
    ~NiBoneLODController() override;
    static NiObject* __cdecl CreateObject();
    static const NiRTTI ms_RTTI;
    static int ms_iGlobalLOD; // PC 011a90c4, -1 leaves the per-controller level alone
    const NiRTTI* GetRTTI() const override;
    NiObject* MakeClone(CloningProcess& process) override;
    void LoadBinary(NiStream& stream) override;
    void LinkObject(NiStream& stream) override;
    bool RegisterStreamables(NiStream& stream) override;
    void SaveBinary(NiStream& stream) override;
    bool IsEqual(NiObject* object) const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void ProcessClone(CloningProcess& process) override;
    void PostLinkObject(NiStream& stream) override;
    using NiTimeController::Update;
    void Update(NiUpdateData& update) override;
    bool TargetIsRequiredType() const override;
    bool SetLOD(int lod);
    void ClearEntries();

    int m_iLOD;
    unsigned int m_uiNumLODs;
    NiTPrimitiveArray<BoneSet*> m_kBoneArray; // src: XBOX_RETAIL_PDB +0x3c (old: m_kBoneSetArray)
    NiTPrimitiveArray<SkinInfoSet*> m_kSkinArray; // src: XBOX_RETAIL_PDB +0x4c (old: m_kSkinInfoSets)
    NiTPrimitiveSet<NiTriBasedGeom*> m_kSkinSet; // src: XBOX_RETAIL_PDB +0x5c (old: m_kShapeGroups)
};
