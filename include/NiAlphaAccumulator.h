#pragma once

#include "NiBackToFrontAccumulator.h"

class NiRenderer;

// pdb: class NiAlphaAccumulator, size 0x34, bases: NiBackToFrontAccumulator, 3 members
class NiAlphaAccumulator : public NiBackToFrontAccumulator
{
  public:
    NiAlphaAccumulator();
    virtual ~NiAlphaAccumulator();

    static const NiRTTI ms_kRTTI;
    virtual const NiRTTI* GetRTTI() const;
    virtual NiObject* MakeClone(CloningProcess& arCloning);
    virtual void LoadBinary(NiStream& arStream);
    virtual void LinkObject(NiStream& arStream);
    virtual bool RegisterStreamables(NiStream& arStream);
    virtual void SaveBinary(NiStream& arStream);
    virtual bool IsEqual(NiObject* apObject) const;
    virtual void RegisterObjectArray(NiVisibleArray* pkVisibleArray);
    virtual bool RegisterObject(NiGeometry* apGeometry);
    virtual void Sort();

    static NiObject* CreateObject();

    void SetObserveNoSortHint(bool bObserveNoSortHint);
    bool GetObserveNoSortHint();
    void SetSortByClosestPoint(bool bSortByClosestPoint);
    bool GetSortByClosestPoint();
    void SetInterfaceSort(bool bInterfaceSort);
    NiAlphaAccumulator& operator=(const NiAlphaAccumulator&);

    void RegisterGeometry(NiGeometry* geometry, NiRenderer* renderer);

    bool m_bObserveNoSortHint;
    bool m_bSortByClosestPoint;
    bool m_bInterfaceSort;
    unsigned char _pad33[1];
};
