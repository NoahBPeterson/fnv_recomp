#pragma once

#include "NiAVObject.h"
#include "NiBound.h"
#include <cstddef>

class NiRenderTargetGroup;

namespace teswater_detail
{
    class NiPoint3;
    class NiMatrix3;
}

#include "NiFrustum.h"

#include "NiRect.h"

class NiCamera : public NiAVObject
{
  public:
    NiCamera();
    static NiObject* CreateObject();
    static const NiRTTI ms_kRTTI;
    const NiRTTI* GetRTTI() const override;
    void GetViewerStrings(NiViewerStringsArray* strings) override;
    void SaveBinary(NiStream& stream) override;
    NiObject* MakeClone(CloningProcess& process) override;
    void CopyMemberData(NiCamera* dest, CloningProcess& process);
    void UpdateWorldToCamera(); // exe 0x00a70ba0
    ~NiCamera() override = default;
    bool IsEqual(NiObject* other) const override;

    void LoadBinary(NiStream& kStream) override;
    void LinkObject(NiStream& kStream) override;
    void UpdateWorldData(NiUpdateData& UpdateData) override;
    void UpdateWorldBound() override;

    const NiFrustum& GetViewFrustum() const;
    float GetMaxFarNearRatio() const;
    void SetMinNearPlaneDist(float fDist, bool bUpdate);
    void AdjustAspectRatio(float scale, unsigned char flag);
    bool ProjectToScreen(const NiPoint3& point, float& x, float& y, float tolerance) const;
    bool WorldToScreen(const NiPoint3& point, float& x, float& y, float& z, float tolerance) const;
    void UpdateViewFrustum(const NiFrustum& frustum);
    void UpdateWorldFrustum();
    void Update(NiUpdateData& data);
    void Update(const NiUpdateData& data);
    NiPoint3 GetWorldTranslation() const;
    NiPoint3 GetWorldForwardVector() const;
    NiPoint3 GetWorldUpVector() const;
    const NiRect<float>& GetViewPort() const;
    unsigned int GetLODAdjust() const;
    NiPoint3 FUN_0045bba0();
    NiPoint3 FUN_0045bba0() const;
    NiPoint3 NiCamera_GetWorldRightVector();
    NiPoint3 NiCamera_GetWorldRightVector() const;
    int ClassifyPoint(const NiPoint3* point);
    bool WindowPixelToRay(long x, long y, NiPoint3& origin, NiPoint3& direction,
                          const NiRenderTargetGroup* group);
    void ScreenPointToRay(float x, float y, NiPoint3& origin, NiPoint3& direction);
    void MapScreenToRay(int x, int y, NiPoint3& origin, NiPoint3& direction, bool flag);
    bool SetLookAt(const NiPoint3& kWorldPt, const NiPoint3& kWorldUp);
    void GetScreenSpaceBounds(const NiBound& kSBound, NiPoint3& kMinBound, NiPoint3& kMaxBound,
                             float fZeroTolerance);

    using NiAVObject::NiAVObject_SetTranslate;
    using NiAVObject::SetRotate_0043fa80;
    using NiAVObject::NiAVObject_GetWorldTranslate;
    void NiAVObject_SetTranslate(const NiPoint3& point);
    void NiAVObject_SetTranslate(const teswater_detail::NiPoint3& point);
    void SetRotate_0043fa80(const NiMatrix3* rotation);
    void SetRotate_0043fa80(const teswater_detail::NiMatrix3* rotation);
    void* TESDataHandler_GetImpactDataSetList();
    void NiCamera_SetMaxFarNearRatio(float ratio);
    void FUN_00712e60(const NiRect<float>& viewport);
    void FUN_00a6faf0(const NiFrustum& frustum);
    bool FitNearAndFarToBound(const NiBound& kBound);
    const NiPoint3& NiAVObject_GetWorldTranslate() const;
    const NiMatrix3& NiAVObject_GetWorldRotate() const;
    void UpdateFields_00a6fae0();

    float m_aafWorldToCam[4][4];
    NiFrustum m_kViewFrustum;
    float m_fMinNearPlaneDist;
    float m_fMaxFarNearRatio;
    NiRect<float> m_kPort;
    float m_fLODAdjust;
};

#if defined(_M_IX86)
static_assert(sizeof(NiCamera) == 0x114, "PC camera allocation");
static_assert(offsetof(NiCamera, m_aafWorldToCam) == 0x9c, "PC camera projection matrix");
static_assert(offsetof(NiCamera, m_kViewFrustum) == 0xdc, "PC camera frustum");
static_assert(offsetof(NiCamera, m_kPort) == 0x100, "PC camera viewport");
static_assert(offsetof(NiCamera, m_fLODAdjust) == 0x110, "PC camera LOD");
#endif
