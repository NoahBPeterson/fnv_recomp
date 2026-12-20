#pragma once

#include "NiTimeController.h"
#include "NiTPrimitiveSet.h"
#include "NiTPrimitiveArray.h"
#include "NiStream.h"

class GeometrySkinInstancePair;
class NiTriBasedGeom;

// pdb: class NiBoneLODController, size 0x68, bases: NiTimeController, 5 members
class NiBoneLODController : public NiTimeController
{
public:
    typedef NiTPrimitiveSet<NiNode*> BoneSet;
    typedef NiTPrimitiveSet<GeometrySkinInstancePair*> SkinInfoSet;

    NiBoneLODController();
    virtual ~NiBoneLODController();
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& process);
    virtual void LoadBinary(NiStream& stream);
    virtual void LinkObject(NiStream& stream);
    virtual bool RegisterStreamables(NiStream& stream);
    virtual void SaveBinary(NiStream& stream);
    virtual bool IsEqual(NiObject* object) const;
    virtual void GetViewerStrings(NiViewerStringsArray* strings);
    virtual void ProcessClone(CloningProcess& process);
    virtual void PostLinkObject(NiStream& stream);
    virtual void Update(NiUpdateData& update);

    using NiTimeController::Update;

    void UpdateLOD(NiUpdateData& update);
    bool TargetIsRequiredType() const override;
    void ClearEntries();
    void AppendViewerStrings(NiViewerStringsArray* strings);
    void CloneFrom(CloningProcess* process);

    NiBoneLODController* FUN_00a550b0();
    void FUN_00a6cfe0(NiBoneLODController* clone, CloningProcess* process);
    NiBoneLODController* CreateClone_00a552c0(CloningProcess& process);
    void FUN_00a541f0(int lod);
    void* FUN_00a553f0(unsigned int flags);
    void FUN_00a6d0c0(CloningProcess* process);

    int m_iLOD;
    unsigned int m_uiNumLODs;
    NiTPrimitiveArray<BoneSet*> m_kBoneArray; // src: XBOX_RETAIL_PDB +0x3c (old: m_kBoneSetArray)
    NiTPrimitiveArray<SkinInfoSet*> m_kSkinArray; // src: XBOX_RETAIL_PDB +0x4c (old: m_kSkinInfoSets)
    NiTPrimitiveSet<NiTriBasedGeom*> m_kSkinSet; // src: XBOX_RETAIL_PDB +0x5c (old: m_kShapeGroups)
};
