// Transform animation controller and the shared single-track clone path.
#define FNV64_NIPOINTER_INLINE_BODIES
#include "NiRefObject_inline.h"
#include "../../../../include/NiControllerTypes.h"
#include "../../../../include/NiViewerStrings.h"
#include "../../../../include/NiCloningProcess.h"
#include "../../../../include/NiTransformController.h"
#include "../../../../include/NiTransformData.h"
#include "../../../../include/NiTransformInterpolator.h"
#include "../../../../include/NiBlendAccumTransformInterpolator.h"
#include "../../../../include/NiBlendTransformInterpolator.h"
#include "../../../../include/NiStream.h"
#include "../../../../include/NiUpdateData.h"
#include <cfloat>

struct RefObj
{
    virtual void vf0();
    virtual void vf4();
    volatile long refCount;
};
void __fastcall FUN_00a6d290(void*);
struct Unknown
{
    void ReleaseReference_00a360d0();
};
// @fnv 0x00a360d0
// src: GUESS 0x00a360d0 (confidence: medium)
void Unknown::ReleaseReference_00a360d0()
{
    RefObj* p = *(RefObj**)((char*)this + 0x34);
    if (p)
    {
        if (InterlockedDecrement(&p->refCount) == 0)
            p->vf4();
    }
    FUN_00a6d290(this);
}

// @fnv 0x00a36560
NiTransformController::NiTransformController() = default;

// Shared deleting destructor 00a56a90 releases the interpolator via the base's NiPointer.
NiTransformController::~NiTransformController() = default;

// @fnv 0x00a36190
void NiTransformController::LoadBinary(NiStream& stream)
{
    NiSingleInterpController::LoadBinary(stream);
    if (stream.m_uiNifFileVersion < 0x0a010068)
        stream.ReadLinkID();
}

// @fnv 0x00a36580
// src: COMMUNITY 0x00a36580
const NiRTTI* NiTransformController::GetRTTI() const
{
    return &NiControllerTypes::Transform;
}

// @fnv 0x00a57780
bool NiTransformController::RegisterStreamables(NiStream& stream)
{
    return NiSingleInterpController::RegisterStreamables(stream);
}

// @fnv 0x00a57c00
void NiTransformController::SaveBinary(NiStream& stream)
{
    NiSingleInterpController::SaveBinary(stream);
}

// @fnv 0x00a36840
void NiTransformController::GetViewerStrings(NiViewerStringsArray* strings)
{
    NiSingleInterpController::GetViewerStrings(strings);
    AppendViewerString(*strings, NiViewerStrings_NiGetViewerString_Title(NiControllerTypes::Transform.m_pcName));
}

static NiQuatTransform TransformControllerPose(const NiAVObject& target)
{
    NiQuaternion rotation(0.f, 0.f, 0.f, 0.f);
    rotation.FromRotationMatrix(target.m_kLocal.m_Rotate);
    NiQuatTransform pose;
    pose.SetRotate(rotation);
    pose.SetTranslate(target.m_kLocal.m_Translate);
    pose.SetScale(target.m_kLocal.m_fScale);
    return pose;
}

// @fnv 0x00a36100
NiInterpolator* NiTransformController::GetInterpolatorAtIndex(unsigned short)
{
    return new NiTransformInterpolator(TransformControllerPose(*static_cast<NiAVObject*>(m_pkTarget)));
}

// @fnv 0x00a38ef0
void NiSingleInterpController::CopyMemberData(NiSingleInterpController* dest, CloningProcess& process)
{
    NiInterpController::CopyMemberData(dest, process);
    if (NiInterpolator* source = m_spInterpolator.m_pObject)
    {
        auto* child = static_cast<NiInterpolator*>(source->CreateSharedClone(process));
        // The PC routine replaces the single slot directly, without virtual dispatch.
        dest->NiSingleInterpController::SetInterpolator(child, 0);
    }
}

extern int DAT_01096694;
struct NiSingleInterpControllerBase
{
    int unk00;
    int unk04;
    int unk08;
    int unk0c;
    int unk10;
    int unk14;
    int unk18;
    int unk1c;
    int unk20;
    int unk24;
    int unk28;
    int unk2c;
    int unk30;
    NiSingleInterpControllerBase();
};
struct FUN_00a35a80_Obj
{
    void BSMultiTargetTreadTransfController_AllocateStorage(int usCount, int ausLinkCount);
};
struct FUN_00a36070 : NiSingleInterpControllerBase
{
    void* m_spControllerInterpolator;
    unsigned short unk38;
    int unk3c;
    unsigned short unk40;
    FUN_00a36070(int a1, int a2);
};
// @fnv 0x00a36070
// This is the multi-target tread constructor, not the transform stream writer.
FUN_00a36070::FUN_00a36070(int a1, int a2)
{
    m_spControllerInterpolator = 0;
    unk38 = 0;
    unk3c = 0;
    *(int**)this = &DAT_01096694;
    unk40 = 0;
    ((FUN_00a35a80_Obj*)this)->BSMultiTargetTreadTransfController_AllocateStorage(a1, a2);
}

// @fnv 0x00a364b0
void NiTransformInterpolator::SetPoseValue(NiQuatTransform pose)
{
    // Each valid channel replaces its keys, but not the data object or cursors.
    // In this layout quaternion X is the second float of the WXYZ group.
    if (pose.qy != -FLT_MAX)
    {
        m_kTransformValue.m_kRotate = pose.m_kRotate;
        m_kTransformValue.qy = pose.qy;
        m_kTransformValue.qz = pose.qz;
        m_kTransformValue.qw = pose.qw;
        if (m_spData.m_pObject)
            m_spData.m_pObject->ReplaceRotAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    }
    if (pose.m_fScale != -FLT_MAX)
    {
        m_kTransformValue.m_fScale = pose.m_fScale;
        if (m_spData.m_pObject)
            m_spData.m_pObject->ReplaceScaleAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    }
    if (pose.m_kTranslate != -FLT_MAX)
    {
        m_kTransformValue.m_kTranslate = pose.m_kTranslate;
        m_kTransformValue.y = pose.y;
        m_kTransformValue.z = pose.z;
        if (m_spData.m_pObject)
            m_spData.m_pObject->ReplacePosAnim(nullptr, 0, NiAnimationKey::NOINTERP);
    }
}

// @fnv 0x00a36590
void NiTransformController::SetInterpolatorForTarget(NiInterpolator* interpolator, unsigned short)
{
    auto* track = static_cast<NiTransformInterpolator*>(interpolator->DynamicCast(&NiTransformInterpolator::ms_RTTI));
    track->SetPoseValue(TransformControllerPose(*static_cast<NiAVObject*>(m_pkTarget)));
}

// @fnv 0x00a36620
// The controller has one transform channel; accumulation selects the blend type.
NiBlendInterpolator* NiTransformController::GetBlendInterpolator(unsigned short, bool managerControlled,
    bool accumulateAnimations, float threshold, unsigned char size)
{
    if (accumulateAnimations)
        return new NiBlendAccumTransformInterpolator(managerControlled, threshold, size);
    return new NiBlendTransformInterpolator(managerControlled, threshold, size);
}

// @fnv 0x00a2fac0
bool NiTransformController::ControlsTransform(NiInterpolator* interpolator, unsigned short) const
{
    return interpolator->IsTransformValueSupported();
}

// @fnv 0x00a36680
void NiTransformController::Update(NiUpdateData& update)
{
    if (m_uiObjectFlags & MANAGERCONTROLLED_MASK)
        m_fScaledTime = INVALID_TIME;
    else if (DontDoUpdate(update.fTime) &&
             (!m_spInterpolator.m_pObject || !m_spInterpolator.m_pObject->AlwaysUpdate()))
        return;

    if (auto* track = m_spInterpolator.m_pObject)
    {
        NiQuatTransform sample;
        if (track->UpdateTransform(m_fScaledTime, m_pkTarget, sample))
            sample.ApplyTo(static_cast<NiAVObject*>(m_pkTarget)->m_kLocal);
    }
}
