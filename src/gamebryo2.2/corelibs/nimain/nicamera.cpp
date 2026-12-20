// NiCamera: scene, projection, streaming and viewport calculations.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "../../../../include/BSFadeNode.h"
#include "NiViewerStrings.h"
#include "../../../../include/NiCamera.h"
#include "../../../../include/NiAVObject.h"
#include "../../../../include/NiRenderer.h"
#include "../../../../include/NiUpdateData.h"
#include "NiStream.h"
#include "NiCloningProcess.h"
#include "NiRTTI.h"
#include "fnv_startup_scene.h"
#include "fnv_native_viewer_strings.inl"
#include "fnv_native_stream_bytes.h"

// Preserve this unit's inline initialization of the time and five update flags.
inline NiUpdateData::NiUpdateData()
    : fTime(0.0f), pad1(false), pad2(false), pad3(false), pad4(false), pad5(false)
{}

// @fnv 0x00a70040; the camera descriptor at 0x011f4a18 inherits from NiAVObject.
const NiRTTI NiCamera::ms_kRTTI("NiCamera", &FnvStartup::NiAVObjectRTTI);
const NiRTTI* NiCamera::GetRTTI() const { return &ms_kRTTI; }

// @fnv 0x00A711B0
// pdb: NiCamera::UpdateWorldData | NiCamera.obj | retail, upstream name already matches, high
// pdb params: UpdateData
void NiCamera::UpdateWorldData(NiUpdateData& UpdateData)
{
    NiAVObject::UpdateWorldData(UpdateData);
    UpdateWorldToCamera();
}

// @fnv 0x00A6FAF0
void NiCamera::UpdateViewFrustum(const NiFrustum& frustum)
{
    m_kViewFrustum.m_fNearPlane = frustum.m_fNearPlane;
    float minimumNear = frustum.m_fFarPlane / m_fMaxFarNearRatio;
    if (m_kViewFrustum.m_fNearPlane < minimumNear)
        m_kViewFrustum.m_fNearPlane = minimumNear;
    if (m_kViewFrustum.m_fNearPlane < m_fMinNearPlaneDist)
        m_kViewFrustum.m_fNearPlane = m_fMinNearPlaneDist;
    m_kViewFrustum.m_fLeftBound = frustum.m_fLeftBound;
    m_kViewFrustum.m_fRightBound = frustum.m_fRightBound;
    m_kViewFrustum.m_fTopBound = frustum.m_fTopBound;
    m_kViewFrustum.m_fBottomBound = frustum.m_fBottomBound;
    m_kViewFrustum.m_fFarPlane = frustum.m_fFarPlane;
    m_kViewFrustum.m_bOrthographic = frustum.m_bOrthographic;
}

// @fnv 0x00A711D0
// pdb: NiCamera::LinkObject | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: spScene, uiSize, i, spScreenPolygon, spScreenTexture
void NiCamera::LinkObject(NiStream& kStream)
{
    NiAVObject::LinkObject(kStream);
    // Keep the obsolete scene alive through the array fixups. The first two
    // arrays acquire temporary references; the short-lived third one does not.
    NiPointer<NiObject> scene(kStream.GetLoadedObject());
    const auto discardArray = [&kStream]() {
        const unsigned count = kStream.GetLinkID();
        for (unsigned i = 0; i < count; ++i) {
            NiPointer<NiObject> discarded(kStream.GetLoadedObject());
        }
    };
    discardArray();
    const unsigned version = kStream.m_uiNifFileVersion;
    if (version >= 0x04010004)
        discardArray();
    if (version >= 0x0a000107 && version < 0x0a00010f) {
        const unsigned count = kStream.GetLinkID();
        for (unsigned i = 0; i < count; ++i)
            kStream.GetLoadedObject();
    }
}

// @fnv 0x00A703A0
// pdb: NiCamera::ViewPointToRay | NiCamera.obj | debug, object-file run extension, low
// pdb params: fVx, fVy, kOrigin, kDir
void NiCamera::ScreenPointToRay(float x, float y, NiPoint3& origin, NiPoint3& direction)
{
    if (m_kViewFrustum.m_bOrthographic)
    {
        NiPoint3 basis1;
        basis1.x = m_kWorld.m_Rotate.m_pEntry[0][0];
        basis1.y = m_kWorld.m_Rotate.m_pEntry[1][0];
        basis1.z = m_kWorld.m_Rotate.m_pEntry[2][0];
        direction = basis1;
        direction.Unitize_004a0c10();

        NiPoint3 basis2;
        basis2.x = m_kWorld.m_Rotate.m_pEntry[0][1];
        basis2.y = m_kWorld.m_Rotate.m_pEntry[1][1];
        basis2.z = m_kWorld.m_Rotate.m_pEntry[2][1];
        NiPoint3 up;
        up.x = y * basis2.x;
        up.y = y * basis2.y;
        up.z = y * basis2.z;
        NiPoint3 basis3;
        basis3.x = m_kWorld.m_Rotate.m_pEntry[0][2];
        basis3.y = m_kWorld.m_Rotate.m_pEntry[1][2];
        basis3.z = m_kWorld.m_Rotate.m_pEntry[2][2];
        NiPoint3 right;
        right.x = x * basis3.x;
        right.y = x * basis3.y;
        right.z = x * basis3.z;
        NiPoint3 basis4;
        basis4.x = m_kWorld.m_Translate.x + right.x;
        basis4.y = m_kWorld.m_Translate.y + right.y;
        basis4.z = m_kWorld.m_Translate.z + right.z;
        NiPoint3 sum;
        sum.x = basis4.x + up.x;
        sum.y = basis4.y + up.y;
        sum.z = basis4.z + up.z;
        origin = sum;
    }
    else
    {
        NiPoint3 basis1;
        basis1.x = m_kWorld.m_Rotate.m_pEntry[0][1];
        basis1.y = m_kWorld.m_Rotate.m_pEntry[1][1];
        basis1.z = m_kWorld.m_Rotate.m_pEntry[2][1];
        NiPoint3 up;
        up.x = y * basis1.x;
        up.y = y * basis1.y;
        up.z = y * basis1.z;
        NiPoint3 basis2;
        basis2.x = m_kWorld.m_Rotate.m_pEntry[0][2];
        basis2.y = m_kWorld.m_Rotate.m_pEntry[1][2];
        basis2.z = m_kWorld.m_Rotate.m_pEntry[2][2];
        NiPoint3 right;
        right.x = x * basis2.x;
        right.y = x * basis2.y;
        right.z = x * basis2.z;
        NiPoint3 basis3;
        basis3.x = m_kWorld.m_Rotate.m_pEntry[0][0];
        basis3.y = m_kWorld.m_Rotate.m_pEntry[1][0];
        basis3.z = m_kWorld.m_Rotate.m_pEntry[2][0];
        NiPoint3 sum;
        sum.x = basis3.x + right.x;
        sum.y = basis3.y + right.y;
        sum.z = basis3.z + right.z;
        NiPoint3 basis4;
        basis4.x = sum.x + up.x;
        basis4.y = sum.y + up.y;
        basis4.z = sum.z + up.z;
        direction = basis4;
        direction.Unitize_004a0c10();
        origin = m_kWorld.m_Translate;
    }
}

// @fnv 0x00A70B40
// pdb: NiCamera::UpdateWorldBound | NiCamera.obj | retail, upstream name already matches, high
void NiCamera::UpdateWorldBound()
{
    EnsureWorldBound();
    reinterpret_cast<NiBound*>(m_kWorldBound)->m_kCenter = m_kWorld.m_Translate;
}

// @fnv 0x0045BBE0
const NiFrustum& NiCamera::GetViewFrustum() const
{
    return m_kViewFrustum;
}

// @fnv 0x00a713e0
// src: XBOX_PDB 0x00a713e0
// pdb: NiCamera::CreateClone | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kCloning
// pdb locals: pkObject
NiObject* NiCamera::MakeClone(CloningProcess& process)
{
    auto* copy = new NiCamera;
    CopyMemberData(copy, process);
    return copy;
}

// @fnv 0x00a71430
// src: EXE 0x00a71430
// pdb: NiCamera::CreateObject | NiCamera.obj | retail, upstream name already matches, high
// pdb locals: pkObject
NiObject* NiCamera::CreateObject()
{
    return new NiCamera;
}

// @fnv 0x00a71020
template <> char* NiRect<float>::ToString(const char* prefix) const
{
    return FormatViewerText(prefix, 64, "%s = (L=%g,R=%g,T=%g,B=%g)",
                            m_fMinimumU, m_fMaximumU, m_fMinimumV, m_fMaximumV);
}

static NiPoint3 CameraWorldColumn(const NiMatrix3& rotation, unsigned column)
{
    NiPoint3 value;
    value.x = rotation.m_pEntry[0][column];
    value.y = rotation.m_pEntry[1][column];
    value.z = rotation.m_pEntry[2][column];
    return value;
}

// @fnv 0x00a71920
void NiCamera::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiAVObject::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(ms_kRTTI.m_pcName));
    AppendViewerString(*strings, m_kViewFrustum.GetViewerString_00a71bc0("m_kViewFrustum"));
    AppendViewerString(*strings, m_kPort.ToString("m_kPort"));
    const char* names[] = { "m_kWorldDir", "m_kWorldUp", "m_kWorldRight" };
    for (unsigned i = 0; i < 3; ++i) {
        NiPoint3 axis = CameraWorldColumn(m_kWorld.m_Rotate, i);
        AppendViewerString(*strings, axis.GetViewerString_00a59af0(names[i]));
    }
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fMinNearPlaneDist", m_fMinNearPlaneDist));
    AppendViewerString(*strings, NiGetViewerString_00a7d550("m_fMaxFarNearRatio", m_fMaxFarNearRatio));
}

// @fnv 0x00a6fb90
// src: COMMUNITY 0x00a6fb90
void NiCamera::AdjustAspectRatio(float scale, unsigned char flag)
{
    if (flag != 0)
    {
        float d = m_kViewFrustum.m_fRightBound - m_kViewFrustum.m_fLeftBound;
        float tc = (float)((d / scale) * 0.5);
        float fSum = (float)((m_kViewFrustum.m_fBottomBound + m_kViewFrustum.m_fTopBound) * 0.5);
        m_kViewFrustum.m_fTopBound = fSum + tc;
        m_kViewFrustum.m_fBottomBound = fSum - tc;
    }
    else
    {
        float d = m_kViewFrustum.m_fTopBound - m_kViewFrustum.m_fBottomBound;
        float tc = (float)((d * scale) * 0.5);
        float fSum = (float)((m_kViewFrustum.m_fRightBound + m_kViewFrustum.m_fLeftBound) * 0.5);
        m_kViewFrustum.m_fRightBound = fSum + tc;
        m_kViewFrustum.m_fLeftBound = fSum - tc;
    }
}

// @fnv 0x00a6ff20
bool NiCamera::IsEqual(NiObject* other) const
{
    const auto* camera = static_cast<const NiCamera*>(other);
    if (NiAVObject::IsEqual(other) && m_kViewFrustum.m_fLeftBound == camera->m_kViewFrustum.m_fLeftBound &&
        m_kViewFrustum.m_fRightBound == camera->m_kViewFrustum.m_fRightBound &&
        m_kViewFrustum.m_fTopBound == camera->m_kViewFrustum.m_fTopBound &&
        m_kViewFrustum.m_fBottomBound == camera->m_kViewFrustum.m_fBottomBound &&
        m_kViewFrustum.m_fNearPlane == camera->m_kViewFrustum.m_fNearPlane &&
        m_kViewFrustum.m_fFarPlane == camera->m_kViewFrustum.m_fFarPlane &&
        m_kPort.m_fMinimumU == camera->m_kPort.m_fMinimumU && m_kPort.m_fMaximumU == camera->m_kPort.m_fMaximumU &&
        m_kPort.m_fMinimumV == camera->m_kPort.m_fMinimumV && m_kPort.m_fMaximumV == camera->m_kPort.m_fMaximumV &&
        m_fLODAdjust == camera->m_fLODAdjust)
        return true;
    return false;
}

// @fnv 0x00a701b0
// pdb: NiCamera::LookAtWorldPoint | NiCamera.obj | retail, call graph, high
// pdb params: kWorldPt, kWorldUp
// pdb locals: kDir, UpdateData, pkParent, kRot, kRight, kUp
bool NiCamera::SetLookAt(const NiPoint3& target, const NiPoint3& worldUp)
{
    NiPoint3 dir;
    dir.x = m_kWorld.m_Translate.x - target.x;
    dir.y = m_kWorld.m_Translate.y - target.y;
    dir.z = m_kWorld.m_Translate.z - target.z;
    if (dir.Dot(dir) < 1e-10f)
        return false;
    dir.Unitize_004a0c10();
    // PC 0053d1a0 returns a unit cross product, including its zero test.
    const NiPoint3 right = worldUp.CrossProduct(dir);
    if (right.Dot(right) < 0.5f)
        return false;
    const NiPoint3 up = dir.CrossProduct(right);
    if (up.Dot(up) < 0.5f)
        return false;
    NiMatrix3 rotation;
    for (unsigned row = 0; row < 3; ++row) {
        rotation.m_pEntry[row][0] = -dir.components[row];
        rotation.m_pEntry[row][1] = up.components[row];
        rotation.m_pEntry[row][2] = right.components[row];
    }
    m_kLocal.m_Rotate = m_pkParent ? m_pkParent->m_kWorld.m_Rotate.TransposeTimes(rotation) : rotation;
    NiUpdateData update;
    UpdateWorldData(update);
    UpdateWorldBound();
    return true;
}

// @fnv 0x00a6fc50
// pdb: NiCamera::ScreenSpaceBoundSize | NiCamera.obj | debug, object-file run extension, low
// pdb params: kSBound, kBoundSize, fZeroTolerance
// pdb locals: fBoundViewDist, fRatio
bool NiCamera::ProjectToScreen(const NiPoint3& kPt, float& fBx, float& fBy, float fZeroTolerance) const
{
    float fW = kPt.x * m_aafWorldToCam[3][0] + kPt.y * m_aafWorldToCam[3][1] + kPt.z * m_aafWorldToCam[3][2] +
               m_aafWorldToCam[3][3];

    if (fW > fZeroTolerance)
    {
        float fInvW = 1.0f / fW;

        fBx = kPt.x * m_aafWorldToCam[0][0] + kPt.y * m_aafWorldToCam[0][1] + kPt.z * m_aafWorldToCam[0][2] +
              m_aafWorldToCam[0][3];
        fBy = kPt.x * m_aafWorldToCam[1][0] + kPt.y * m_aafWorldToCam[1][1] + kPt.z * m_aafWorldToCam[1][2] +
              m_aafWorldToCam[1][3];

        fBx = fBx * fInvW;
        fBy = fBy * fInvW;

        if (fBx >= -1.0f && fBx <= 1.0f && fBy >= -1.0f && fBy <= 1.0f)
        {
            fBx = (m_kPort.m_fMaximumU - m_kPort.m_fMinimumU) * 0.5 * fBx;
            fBy = (m_kPort.m_fMinimumV - m_kPort.m_fMaximumV) * 0.5 * fBy;
            fBx += (m_kPort.m_fMaximumU + m_kPort.m_fMinimumU) * 0.5;
            fBy += (m_kPort.m_fMaximumV + m_kPort.m_fMinimumV) * 0.5;
            return true;
        }
    }

    return false;
}

// Reads camera frustum, port, and trailing values from a NiStream, handling NIF version differences for flags and orthographic projection.
// @fnv 0x00a71450
// src: XBOX_PDB 0x00a71450
// pdb: NiCamera::LoadBinary | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: usObsolete, kValue
void NiCamera::LoadBinary(NiStream& kStream)
{
    NiAVObject::LoadBinary(kStream);

    const unsigned version = kStream.m_uiNifFileVersion;
    if (version >= 0x0a000102) {
        unsigned short obsolete;
        FnvStartup::ReadStreamValue(kStream, obsolete);
    }
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fLeftBound);
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fRightBound);
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fTopBound);
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fBottomBound);
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fNearPlane);
    FnvStartup::ReadStreamValue(kStream, m_kViewFrustum.m_fFarPlane);

    if (version < 0x0A000105)
        m_kViewFrustum.m_bOrthographic = false;
    else
    {
        unsigned char ucOrthographic;
        FnvStartup::ReadStreamValue(kStream, ucOrthographic);
        m_kViewFrustum.m_bOrthographic = (ucOrthographic != 0);
    }

    FnvStartup::ReadStreamValue(kStream, m_kPort.m_fMinimumU);
    FnvStartup::ReadStreamValue(kStream, m_kPort.m_fMaximumU);
    FnvStartup::ReadStreamValue(kStream, m_kPort.m_fMinimumV);
    FnvStartup::ReadStreamValue(kStream, m_kPort.m_fMaximumV);
    FnvStartup::ReadStreamValue(kStream, m_fLODAdjust);

    kStream.ReadLinkID();
    kStream.ReadLinkArray();
    if (version >= 0x04010004)
        kStream.ReadLinkArray();
    if (version >= 0x0a000107 && version < 0x0a00010f)
        kStream.ReadLinkArray();
}

#include <math.h>
static inline float CamAbs(float fValue)
{
    return float(fabs(fValue));
}

// Projects a world-space point into camera/screen space using m_aafWorldToCam and m_kPort, writing the result to fBx, fBy, fBz.
// @fnv 0x00a6fdb0
// src: XBOX_DEBUG_PDB 0x00a6fdb0
// pdb: NiCamera::WorldPtToScreenPt3 | NiCamera.obj | debug, call graph (shared callers), high
// pdb params: kPt, fBx, fBy, fBz, fZeroTolerance
// pdb locals: bret, fW, fInvW
bool NiCamera::WorldToScreen(const NiPoint3& kPt, float& fBx, float& fBy, float& fBz,
                                          float fZeroTolerance) const
{
    bool bResult = false;
    float fW = m_aafWorldToCam[3][0] * kPt.x + m_aafWorldToCam[3][1] * kPt.y + m_aafWorldToCam[3][2] * kPt.z +
               m_aafWorldToCam[3][3];
    fW = CamAbs(fW);
    if (fW > fZeroTolerance)
    {
        bResult = true;
        float fInvW = 1.0f / fW;
        fBx = m_aafWorldToCam[0][0] * kPt.x + m_aafWorldToCam[0][1] * kPt.y + m_aafWorldToCam[0][2] * kPt.z +
              m_aafWorldToCam[0][3];
        fBy = m_aafWorldToCam[1][0] * kPt.x + m_aafWorldToCam[1][1] * kPt.y + m_aafWorldToCam[1][2] * kPt.z +
              m_aafWorldToCam[1][3];
        fBx = fBx * fInvW;
        fBy = fBy * fInvW;
        fBx *= (m_kPort.m_fMaximumU - m_kPort.m_fMinimumU) * 0.5f;
        fBy *= (m_kPort.m_fMinimumV - m_kPort.m_fMaximumV) * 0.5f;
        fBx += (m_kPort.m_fMaximumU + m_kPort.m_fMinimumU) * 0.5f;
        fBy += (m_kPort.m_fMaximumV + m_kPort.m_fMinimumV) * 0.5f;
        float fZ = m_aafWorldToCam[2][0] * kPt.x + m_aafWorldToCam[2][1] * kPt.y + m_aafWorldToCam[2][2] * kPt.z +
                   m_aafWorldToCam[2][3];
        fBz = fZ * fInvW;
    }
    return bResult;
}

inline NiPoint3 Scaled(float radius, const NiPoint3& unit)
{
    NiPoint3 result;
    result.x = radius * unit.x;
    result.y = radius * unit.y;
    result.z = radius * unit.z;
    return result;
}

__forceinline NiPoint3 Added(const NiPoint3& a, const NiPoint3& b)
{
    NiPoint3 result;
    result.x = a.x + b.x;
    result.y = a.y + b.y;
    result.z = a.z + b.z;
    return result;
}

__forceinline void ClampBounds(float& lower, float& upper, float minimum, float maximum)
{
    if (lower < minimum)
    {
        lower = minimum;
        if (upper < minimum)
            upper = minimum;
        else if (upper > maximum)
            upper = maximum;
    }
    else if (upper > maximum)
    {
        upper = maximum;
        if (lower > maximum)
            lower = maximum;
    }
}

__forceinline void FullBound(NiPoint3& lo, NiPoint3& hi)
{
    lo.y = -1.0f;
    lo.x = -1.0f;
    hi.y = 1.0f;
    hi.x = 1.0f;
}

// @fnv 0x00a705f0
// src: XBOX_PDB 0x00a705f0
// pdb: NiCamera::ScreenSpaceBoundBound | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kSBound, kMinBound, kMaxBound, fZeroTolerance
// pdb locals: fInvFmN, kCSmLoc, kCenter, fMaxZ, sphereUp, fMinZ, kTmp, fW, fRadius, kSphereRight
void NiCamera::GetScreenSpaceBounds(const NiBound& kSBound, NiPoint3& kMinBound, NiPoint3& kMaxBound, float fZeroTolerance)
{
    NiPoint3& kMinPoint = kMinBound;
    NiPoint3& kMaxPoint = kMaxBound;
    const NiPoint3 kTargetCenter = kSBound.m_kCenter;
    float fRadius = kSBound.m_fRadius;
    NiPoint3 kScratch;
    kScratch.x = kTargetCenter.x - m_kWorld.m_Translate.x;
    kScratch.y = kTargetCenter.y - m_kWorld.m_Translate.y;
    kScratch.z = kTargetCenter.z - m_kWorld.m_Translate.z;
    float fInv = 1.0f / (m_kViewFrustum.m_fFarPlane - m_kViewFrustum.m_fNearPlane);
    NiPoint3 kCol0;
    kCol0.x = m_kWorld.m_Rotate.m_pEntry[0][0];
    kCol0.y = m_kWorld.m_Rotate.m_pEntry[1][0];
    kCol0.z = m_kWorld.m_Rotate.m_pEntry[2][0];
    float m_fProjectionDepth = kCol0.x * kScratch.x + kCol0.y * kScratch.y + kCol0.z * kScratch.z;
    m_fProjectionDepth = m_fProjectionDepth - m_kViewFrustum.m_fNearPlane;
    if (m_kViewFrustum.m_bOrthographic)
    {
        kMinPoint.z = 0.0f;
        kMaxPoint.z = 0.0f;
    }
    else
    {
        kMinPoint.z = float(m_fProjectionDepth - fRadius) * fInv;
        kMaxPoint.z = float(m_fProjectionDepth + fRadius) * fInv;
    }
    {
        NiPoint3 kRel;
        kRel.x = m_kWorld.m_Rotate.m_pEntry[0][1];
        kRel.y = m_kWorld.m_Rotate.m_pEntry[1][1];
        kRel.z = m_kWorld.m_Rotate.m_pEntry[2][1];
        NiPoint3 kCross = Scaled(fRadius, kScratch.CrossProduct(kRel));
        NiPoint3 kPt;
        kPt.x = kTargetCenter.x - kCross.x;
        kPt.y = kTargetCenter.y - kCross.y;
        kPt.z = kTargetCenter.z - kCross.z;
        float fW = kPt.x * m_aafWorldToCam[3][0] + (double)(kPt.y * m_aafWorldToCam[3][1]) +
                   (double)(kPt.z * m_aafWorldToCam[3][2]) + m_aafWorldToCam[3][3];
        if (fW > fZeroTolerance)
        {
        }
        else
        {
            FullBound(kMinPoint, kMaxPoint);
            ClampBounds(kMinPoint.z, kMaxPoint.z, 0.0f, 1.0f);
            return;
        }
        float coordinateX = kPt.x;
        float coordinateZ = kPt.z;
        kMinPoint.x = (coordinateX * m_aafWorldToCam[0][0] + kPt.y * m_aafWorldToCam[0][1] +
                       coordinateZ * m_aafWorldToCam[0][2] + m_aafWorldToCam[0][3]) /
                      fW;
        NiPoint3 kPositive = Added(kTargetCenter, kCross);
        float fWMax = kPositive.x * m_aafWorldToCam[3][0] + kPositive.y * m_aafWorldToCam[3][1] +
                      kPositive.z * m_aafWorldToCam[3][2] + m_aafWorldToCam[3][3];
        if (fWMax > fZeroTolerance)
        {
        }
        else
        {
            FullBound(kMinPoint, kMaxPoint);
            ClampBounds(kMinPoint.z, kMaxPoint.z, 0.0f, 1.0f);
            return;
        }
        kMaxPoint.x = (kPositive.x * m_aafWorldToCam[0][0] + kPositive.y * m_aafWorldToCam[0][1] +
                       kPositive.z * m_aafWorldToCam[0][2] + m_aafWorldToCam[0][3]) /
                      fWMax;
    }
    {
        NiPoint3 kRel;
        kRel.x = m_kWorld.m_Rotate.m_pEntry[0][2];
        kRel.y = m_kWorld.m_Rotate.m_pEntry[1][2];
        kRel.z = m_kWorld.m_Rotate.m_pEntry[2][2];
        NiPoint3 kCross = Scaled(fRadius, kRel.CrossProduct(kScratch));
        NiPoint3 kPt;
        kPt.x = kTargetCenter.x - kCross.x;
        kPt.y = kTargetCenter.y - kCross.y;
        kPt.z = kTargetCenter.z - kCross.z;
        float fW = kPt.x * m_aafWorldToCam[3][0] + kPt.y * m_aafWorldToCam[3][1] + kPt.z * m_aafWorldToCam[3][2] +
                   m_aafWorldToCam[3][3];
        if (fW > fZeroTolerance)
        {
        }
        else
        {
            FullBound(kMinPoint, kMaxPoint);
            ClampBounds(kMinPoint.z, kMaxPoint.z, 0.0f, 1.0f);
            return;
        }
        kMinPoint.y = ((double)(kPt.x * m_aafWorldToCam[1][0]) + (double)(kPt.y * m_aafWorldToCam[1][1]) +
                       kPt.z * m_aafWorldToCam[1][2] + m_aafWorldToCam[1][3]) /
                      fW;
        NiPoint3 kPositive;
        kPositive.x = kTargetCenter.x + kCross.x;
        kPositive.y = kTargetCenter.y + kCross.y;
        kPositive.z = kTargetCenter.z + kCross.z;
        float fWMax = kPositive.x * m_aafWorldToCam[3][0] + kPositive.y * m_aafWorldToCam[3][1] +
                      kPositive.z * m_aafWorldToCam[3][2] + m_aafWorldToCam[3][3];
        if (fWMax > fZeroTolerance)
        {
        }
        else
        {
            FullBound(kMinPoint, kMaxPoint);
            ClampBounds(kMinPoint.z, kMaxPoint.z, 0.0f, 1.0f);
            return;
        }
        kMaxPoint.y = (kPositive.x * m_aafWorldToCam[1][0] + kPositive.y * m_aafWorldToCam[1][1] +
                       kPositive.z * m_aafWorldToCam[1][2] + m_aafWorldToCam[1][3]) /
                      fWMax;
    }
    ClampBounds(kMinPoint.x, kMaxPoint.x, -1.0f, 1.0f);
    ClampBounds(kMinPoint.y, kMaxPoint.y, -1.0f, 1.0f);

    ClampBounds(kMinPoint.z, kMaxPoint.z, 0.0f, 1.0f);
}

// Computes the m_aafWorldToCam matrix from the camera orientation, translation, and view frustum for orthographic or perspective projection.
// @fnv 0x00a70ba0
// pdb: NiCamera::WorldToCameraMatrix | NiCamera.obj | retail, call graph, high
// pdb locals: kDVector, fV13, fV03, kLoc, fTmB, fFmN, kUVector, kRVector, fTpB, fRmL, fV23, fRpL, fP03, fP13, fP23, fP11, fP22, fP00, fP02, fP12
void NiCamera::UpdateWorldToCamera()
{
    const NiPoint3 kWorldPosition = CameraWorldColumn(m_kWorld.m_Rotate, 0);
    const NiPoint3& kLoc = m_kWorld.m_Translate;
    const NiPoint3 kUp = CameraWorldColumn(m_kWorld.m_Rotate, 1);
    const NiPoint3 kRight = CameraWorldColumn(m_kWorld.m_Rotate, 2);

    float fRightDot = -kLoc.Dot(kRight);
    float fUpDot = -kLoc.Dot(kUp);
    float fDirDot = -kLoc.Dot(kWorldPosition);

    float fRpL = m_kViewFrustum.m_fRightBound + m_kViewFrustum.m_fLeftBound;
    float fBpT = m_kViewFrustum.m_fBottomBound + m_kViewFrustum.m_fTopBound;
    float fInvRmL = 1.0f / (m_kViewFrustum.m_fRightBound - m_kViewFrustum.m_fLeftBound);
    float fInvTmB = 1.0f / (m_kViewFrustum.m_fTopBound - m_kViewFrustum.m_fBottomBound);
    float fInvFmN = 1.0f / (m_kViewFrustum.m_fFarPlane - m_kViewFrustum.m_fNearPlane);

    if (m_kViewFrustum.m_bOrthographic)
    {
        float f2RmL = (float)(2.0 * fInvRmL);
        float f2TmB = (float)(2.0 * fInvTmB);
        m_aafWorldToCam[0][0] = kRight.x * f2RmL;
        m_aafWorldToCam[0][1] = kRight.y * f2RmL;
        m_aafWorldToCam[0][2] = kRight.z * f2RmL;
        float fA = fRpL * fInvRmL;
        m_aafWorldToCam[0][3] = fA + fRightDot * f2RmL;
        m_aafWorldToCam[1][0] = kUp.x * f2TmB;
        m_aafWorldToCam[1][1] = kUp.y * f2TmB;
        m_aafWorldToCam[1][2] = kUp.z * f2TmB;
        float fB = fBpT * fInvTmB;
        m_aafWorldToCam[1][3] = fB + fUpDot * f2TmB;
        m_aafWorldToCam[2][0] = kWorldPosition.x * fInvFmN;
        m_aafWorldToCam[2][1] = kWorldPosition.y * fInvFmN;
        m_aafWorldToCam[2][2] = kWorldPosition.z * fInvFmN;
        float fC = -m_kViewFrustum.m_fNearPlane * fInvFmN;
        m_aafWorldToCam[2][3] = fDirDot * fInvFmN + fC;
        m_aafWorldToCam[3][0] = 0.0f;
        m_aafWorldToCam[3][1] = 0.0f;
        m_aafWorldToCam[3][2] = 0.0f;
        m_aafWorldToCam[3][3] = 1.0f;
    }
    else
    {
        float f2RmL = (float)(2.0 * fInvRmL);
        float fA = -fRpL * fInvRmL;
        float f2TmB = (float)(2.0 * fInvTmB);
        float fB = -fBpT * fInvTmB;
        float fF = m_kViewFrustum.m_fFarPlane * fInvFmN;
        m_aafWorldToCam[0][0] = fA * kWorldPosition.x + f2RmL * kRight.x;
        m_aafWorldToCam[0][1] = fA * kWorldPosition.y + f2RmL * kRight.y;
        m_aafWorldToCam[0][2] = fA * kWorldPosition.z + f2RmL * kRight.z;
        m_aafWorldToCam[0][3] = fA * fDirDot + f2RmL * fRightDot;
        m_aafWorldToCam[1][0] = fB * kWorldPosition.x + f2TmB * kUp.x;
        m_aafWorldToCam[1][1] = fB * kWorldPosition.y + f2TmB * kUp.y;
        m_aafWorldToCam[1][2] = fB * kWorldPosition.z + f2TmB * kUp.z;
        m_aafWorldToCam[1][3] = fB * fDirDot + f2TmB * fUpDot;
        m_aafWorldToCam[2][0] = fF * kWorldPosition.x;
        m_aafWorldToCam[2][1] = fF * kWorldPosition.y;
        m_aafWorldToCam[2][2] = fF * kWorldPosition.z;
        float fC = -m_kViewFrustum.m_fNearPlane * fF;
        m_aafWorldToCam[2][3] = fF * fDirDot + fC;
        m_aafWorldToCam[3][0] = kWorldPosition.x;
        m_aafWorldToCam[3][1] = kWorldPosition.y;
        m_aafWorldToCam[3][2] = kWorldPosition.z;
        m_aafWorldToCam[3][3] = fDirDot;
    }
}

// Copies NiCamera state from source to destination via base copy, memcpy, and field assignments.
// @fnv 0x00a70f60
// src: XBOX_PDB 0x00a70f60
// pdb: NiCamera::CopyMembers | NiCamera.obj | retail, upstream name already matches, high
// pdb params: pkDest, kCloning
// pdb locals: uiDestSize
void NiCamera::CopyMemberData(NiCamera* dest, CloningProcess& process)
{
    NiAVObject::CopyMembers_00a5ac90(dest, process);
    std::memcpy(dest->m_aafWorldToCam, m_aafWorldToCam, sizeof(m_aafWorldToCam));
    dest->m_kWorld.m_Translate = m_kWorld.m_Translate;
    std::memcpy(&dest->m_kViewFrustum, &m_kViewFrustum, sizeof(m_kViewFrustum));
    dest->m_kPort = m_kPort;
    dest->m_fLODAdjust = m_fLODAdjust;
    dest->m_fMinNearPlaneDist = m_fMinNearPlaneDist;
    dest->m_fMaxFarNearRatio = m_fMaxFarNearRatio;
}

// @fnv 0x00a71080
// pdb: NiCamera::WindowPointToRay | NiCamera.obj | debug, call graph, medium
// pdb params: lWx, lWy, kOrigin, kDir, pkTarget
// pdb locals: bConverted, fPy, pkRenderer, fBy, fPx, fBx, fVy, fVx
bool NiCamera::WindowPixelToRay(long aiScreenX, long aiScreenY, NiPoint3& origin, NiPoint3& direction,
                                     const NiRenderTargetGroup* apRenderTargetGroup)
{
    if (!NiRenderer::ms_pRenderer)
        return false;
    float fMappedU, fMappedV;
    {
        float mappedX, mappedY;
        if (!NiRenderer::ms_pRenderer->MapScreenCoordinates(aiScreenX, aiScreenY, mappedX, mappedY,
                                                            apRenderTargetGroup))
            return false;
        if (mappedX > m_kPort.m_fMaximumU || mappedX < m_kPort.m_fMinimumU || mappedY > m_kPort.m_fMinimumV ||
            mappedY < m_kPort.m_fMaximumV)
            return false;
        fMappedU = mappedX;
        fMappedV = mappedY;
    }
    ScreenPointToRay(
        m_kViewFrustum.m_fLeftBound +
            (m_kViewFrustum.m_fRightBound - m_kViewFrustum.m_fLeftBound) *
                static_cast<float>((fMappedU - m_kPort.m_fMinimumU) / (m_kPort.m_fMaximumU - m_kPort.m_fMinimumU)),
        m_kViewFrustum.m_fBottomBound +
            (m_kViewFrustum.m_fTopBound - m_kViewFrustum.m_fBottomBound) *
                static_cast<float>((fMappedV - m_kPort.m_fMaximumV) / (m_kPort.m_fMinimumV - m_kPort.m_fMaximumV)),
        origin, direction);
    return true;
}

// Saves the camera's AV object data, view frustum, port, and link ID to the binary stream.
// @fnv 0x00a716c0
// src: XBOX_PDB 0x00a716c0
// pdb: NiCamera::SaveBinary | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kStream
// pdb locals: bOrtho, uiSize, usObsolete
void NiCamera::SaveBinary(NiStream& kStream)
{
    NiAVObject::SaveBinary(kStream);

    unsigned short usFlags = 0;
    FnvStartup::WriteStreamValue(kStream, usFlags);

    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fLeftBound);
    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fRightBound);
    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fTopBound);
    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fBottomBound);
    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fNearPlane);
    FnvStartup::WriteStreamValue(kStream, m_kViewFrustum.m_fFarPlane);
    unsigned char bOrtho = m_kViewFrustum.m_bOrthographic;
    FnvStartup::WriteStreamValue(kStream, bOrtho);

    FnvStartup::WriteStreamValue(kStream, m_kPort.m_fMinimumU);
    FnvStartup::WriteStreamValue(kStream, m_kPort.m_fMaximumU);
    FnvStartup::WriteStreamValue(kStream, m_kPort.m_fMinimumV);
    FnvStartup::WriteStreamValue(kStream, m_kPort.m_fMaximumV);

    FnvStartup::WriteStreamValue(kStream, m_fLODAdjust);

    kStream.SaveLinkID(static_cast<const NiObject*>(nullptr));

    unsigned int emptyArray = 0;
    FnvStartup::WriteStreamValue(kStream, emptyArray);
    FnvStartup::WriteStreamValue(kStream, emptyArray);
}

// @fnv 0x00a712f0
// pdb: NiCamera::NiCamera | NiCamera.obj | retail, upstream name already matches, high
// pdb locals: UpdateData
NiCamera::NiCamera()
{
    m_kViewFrustum.m_bOrthographic = false;
    m_kViewFrustum.m_fNearPlane = 1.0f;
    m_kViewFrustum.m_fFarPlane = 2.0f;
    m_kViewFrustum.m_fTopBound = 0.5f;
    m_kViewFrustum.m_fBottomBound = -0.5f;
    m_kViewFrustum.m_fLeftBound = -0.5f;
    m_kViewFrustum.m_fRightBound = 0.5f;
    m_fMinNearPlaneDist = 0.1f;
    m_fMaxFarNearRatio = 10000.0f; // PC 0x01022958
    m_kPort.m_fMinimumV = 1.0f;
    m_kPort.m_fMaximumU = 1.0f;
    m_fLODAdjust = 1.0f;
    m_kPort.m_fMaximumV = 0.0f;
    m_kPort.m_fMinimumU = 0.0f;

    NiUpdateData kData;
    NiAVObject::UpdateWorldData(kData);
    UpdateWorldToCamera();
    UpdateWorldBound();
}

inline NiPoint3 CameraForwardVector(const NiCamera& camera)
{
    NiPoint3 direction;
    direction.x = camera.m_kWorld.m_Rotate.m_pEntry[0][0];
    direction.y = camera.m_kWorld.m_Rotate.m_pEntry[1][0];
    direction.z = camera.m_kWorld.m_Rotate.m_pEntry[2][0];
    return direction;
}

inline NiPoint3 CameraPointDifference(const NiPoint3& first, const NiPoint3& second)
{
    NiPoint3 difference;
    difference.x = first.x - second.x;
    difference.y = first.y - second.y;
    difference.z = first.z - second.z;
    return difference;
}

// Projects a bound onto the camera's forward axis to set the view frustum near/far planes, then updates world data and bound.
// @fnv 0x00a70080
// src: COMMUNITY 0x00a70080
// pdb: NiCamera::FitNearAndFarToBound | NiCamera.obj | retail, upstream name already matches, high
// pdb params: kBound
// pdb locals: fDistToCenter, UpdateData, kCenter, fMinMinDist, fMaxDist, fMinDist
bool NiCamera::FitNearAndFarToBound(const NiBound& kBound)
{
    NiPoint3 kWDir = CameraForwardVector(*this);
    NiPoint3 kDiff = CameraPointDifference(kBound.m_kCenter, m_kWorld.m_Translate);
    float fProjection = kWDir.x * kDiff.x + kWDir.y * kDiff.y + kDiff.z * kWDir.z;
    float fNear = fProjection - kBound.m_fBoundRadius;
    float fFar = fProjection + kBound.m_fBoundRadius;
    if (fFar <= 0.0f)
        return false;
    float minimum = fFar / m_fMaxFarNearRatio;
    if (fNear < minimum)
        fNear = minimum;
    if (fNear < m_fMinNearPlaneDist)
        fNear = m_fMinNearPlaneDist;
    m_kViewFrustum.m_fNearPlane = fNear;
    m_kViewFrustum.m_fFarPlane = fFar;
    NiUpdateData update;
    UpdateWorldData(update);
    UpdateWorldBound();
    return true;
}
