#pragma once

#include "NiObject.h"
#include <cstddef>

class NiAVObject;
class NiUpdateData;

// pdb: class NiCollisionObject, size 0xc, bases: NiObject, 1 members
class NiCollisionObject : public NiObject
{
  public:
    NiCollisionObject();
    NiCollisionObject(NiAVObject*);
    ~NiCollisionObject() override = 0;

    static const NiRTTI ms_RTTI;
    const NiRTTI* GetRTTI() const override;

    void LoadBinary(NiStream&) override;
    void LinkObject(NiStream&) override;
    bool RegisterStreamables(NiStream&) override;
    void SaveBinary(NiStream&) override;
    bool IsEqual(NiObject*) const override;
    void GetViewerStrings(NiViewerStringsArray*) override;
    void AddViewerStrings(NiViewerStringsArray*) override;

    virtual void SetSceneObject(NiAVObject*);
    virtual void Unk_24(NiUpdateData&) = 0;
    virtual void Unk25() = 0;
    virtual void Initialize(void* data);
    virtual void UpdateCollideState(unsigned version, unsigned userVersion);

    using NiObject::Clone;
    NiCollisionObject* Clone(CloningProcess&);
    void Unk24(void* state);

    NiAVObject* m_pkSceneObject;
};

#if !defined(_WIN64)
static_assert(sizeof(NiCollisionObject) == 0xc && offsetof(NiCollisionObject, m_pkSceneObject) == 8,
              "PC collision owner layout");
#endif
