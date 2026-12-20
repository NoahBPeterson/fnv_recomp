#pragma once

#include "NiObject.h"

class NiAVObject;
class NiCamera;
class NiGeometry;
class NiVisibleArray;

// pdb: class NiAccumulator, size 0xc, bases: NiObject, 1 members
class NiAccumulator : public NiObject
{
  public:
    static const NiRTTI ms_kRTTI;
    NiAccumulator();
    const NiRTTI* GetRTTI() const override;
    virtual ~NiAccumulator();

    virtual void StartAccumulating(const NiCamera* pkCamera);
    virtual void FinishAccumulating();
    virtual void RegisterObjectArray(NiVisibleArray* pkVisibleArray) = 0;
    virtual bool RegisterObject(NiGeometry* pkGeom);
    virtual bool AddShared(NiAVObject* object);
    virtual void ClearSharedMap();

    void SetSortingCamera(const NiCamera* camera);
    void ClearCamera();

    const NiCamera* m_pkCamera;
};
