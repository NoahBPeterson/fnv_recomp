#!/usr/bin/env python3
"""Win32 blend NIF payload checks after tools/build_niobject.py."""

import argparse
import subprocess

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_pass_pool import section
from x64_sources import prepare_selected_tree


OUT = ROOT / 'out/win32-dec14-blend-test'
ANIM = 'src/gamebryo2.2/corelibs/nianimation/'
QUAT = 'src/gamebryo2.2/corelibs/nimain/niquaternion.cpp'


def channel_slots(cls):
    return (
        f'unsigned short {cls}::GetKeyChannelCount(',
        f'unsigned int {cls}::GetColorKeyCount(',
        f'NiAnimationKey::KeyType {cls}::GetKeyType(',
        f'NiAnimationKey::KeyContent {cls}::GetKeyContent(',
        f'NiAnimationKey* {cls}::GetChannelKeys(',
        f'unsigned char {cls}::GetColorKeySize(',
        f'bool {cls}::GetChannelPosed(',
    )


SCALAR_BLEND_UPDATES = {
    ANIM + 'niblendboolinterpolator.cpp': (
        'NiBlendBoolInterpolator::NiBlendBoolInterpolator(',
        'bool NiBlendBoolInterpolator::StoreSingleValue(', 'bool NiBlendBoolInterpolator::BlendValues(',
        'bool NiBlendBoolInterpolator::UpdateBool('),
    ANIM + 'niblendfloatinterpolator.cpp': (
        'bool NiBlendFloatInterpolator::StoreSingleValue(', 'bool NiBlendFloatInterpolator::BlendValues(',
        'bool NiBlendFloatInterpolator::UpdateFloat('),
}


ACCUM_UPDATES = {
    QUAT: ('inline float QuaternionSqrt(', 'void NiQuaternion::FromRotationMatrix(const NiMatrix3&'),
    ANIM + 'nitransformdata.inl': ('NiQuaternion NiQuaternion::UnitInverse(',),
    ANIM + 'niquattransform.cpp': (
        'void NiQuatTransform::SetTranslate(', 'void NiQuatTransform::SetRotate(', 'void NiQuatTransform::SetScale(',
        'void NiQuatTransform::SetTranslateValid(', 'void NiQuatTransform::SetRotateValid(',
        'void NiQuatTransform::SetScaleValid(', 'bool NiQuatTransform::IsTranslateXNotNegatedConstant(',
        'NiQuaternion NiQuaternion::operator*(const NiQuaternion&',
        'static NiQuatTransform ComposeTransforms(', 'static void InvertTransform(',
        'NiQuatTransform NiQuatTransform::HierApply(', 'NiQuatTransform NiQuatTransform::operator*(',
        'void NiQuatTransform::HierInvert(', 'void NiQuatTransform::Invert('),
    ANIM + 'nipathinterpolator.cpp': (
        'inline bool PointEquals(', 'inline void NiQuatTransform::MakeInvalid(',
        'void NiPathInterpolator::FindKeyPair(', 'bool NiPathInterpolator::UpdateTransform('),
    ANIM + 'niblendaccumtransforminterpolator.inl': (
        'void NiBlendAccumTransformInterpolator::ClearAccumulatedTransform(',),
    ANIM + 'niblendaccumtransforminterpolator.cpp': (
        '__forceinline void InvalidateAccumulatedValue(',
        'unsigned char NiBlendAccumTransformInterpolator::AddInterpolatorItem(',
        'bool NiBlendAccumTransformInterpolator::vf59(',
        'void NiBlendAccumTransformInterpolator::CalculateSingleValue(',
        'bool NiBlendAccumTransformInterpolator::StoreSingleValue(',
        'static NiQuaternion TransformRotation(', 'static void SetRotation(',
        'static void SetReferenceRotation(', 'static void RotateTranslation(',
        '__forceinline void SetTransformTranslationAndRotation(',
        'void __fastcall NiBlendAccumTransformInterpolator_CalculateValue(NiBlendAccumTransformInterpolator* self',
        'bool __fastcall NiBlendAccumTransformInterpolator_BlendValues(NiBlendAccumTransformInterpolator* self',
        'bool NiBlendAccumTransformInterpolator::UpdateTransform('),
    ANIM + 'niblendaccumtransforminterpolator_decl_variant.cpp': (
        'void NiBlendAccumTransformInterpolator::RemoveInterpolatorAt(',),
}


PARTS = {
    'src/staging/blk_00a40000_o2.cpp': ('NiObject* NiObject::Clone()',),
    ANIM + 'niinterpolator.cpp': (
        'void NiInterpolator::LoadBinary(',
        'NiInterpolator::NiInterpolator(',
        'const NiRTTI* NiInterpolator::GetRTTI(',
        'void NiInterpolator::GetViewerStrings(',
        'bool NiInterpolator::UpdateTransform(',
        'bool NiInterpolator::UpdateColorA(',
        'bool NiInterpolator::UpdatePoint3(',
        'bool NiInterpolator::UpdateQuaternion(',
        'bool NiInterpolator::UpdateFloat(',
        'bool NiInterpolator::UpdateBool(',
        'bool NiInterpolator::IsBoolValueSupported(',
        'bool NiInterpolator::IsFloatValueSupported(',
        'bool NiInterpolator::IsQuaternionValueSupported(',
        'bool NiInterpolator::IsPoint3ValueSupported(',
        'bool NiInterpolator::IsColorAValueSupported(',
        'bool NiInterpolator::IsTransformValueSupported(',
        'void NiInterpolator::Collapse(',
        'void NiInterpolator::SetActiveTimeRange(',
        'void NiInterpolator::GetInterpolatorTimeRange(',
        'NiInterpolator* NiInterpolator::CloneForTimeRange(',
        'bool NiInterpolator::ResolveTargetObject(',
        'bool NiInterpolator::SetUpDependencies(',
        'bool NiInterpolator::AlwaysUpdate(',
        'NiBoolInterpolator* NiInterpolator::IsNiBoolInterpolator(',
    ),
    ANIM + 'nikeybasedinterpolator_o2_variant.cpp': (
        'NiKeyBasedInterpolator::NiKeyBasedInterpolator(', 'void NiKeyBasedInterpolator::LoadBinary(',
        'const NiRTTI* NiKeyBasedInterpolator::GetRTTI(', 'void NiKeyBasedInterpolator::GetViewerStrings(',
        'static NiAnimationKey* KeyAt(', 'void NiKeyBasedInterpolator::GetInterpolatorTimeRange('),
    'src/staging/blk_00a20000_o2.cpp': ('NiObject* __cdecl NiFloatInterpolator::CreateObject()',),
    ANIM + 'nifloatkey.cpp': ('float NiFloatKey::InterpolatePosition(', 'float NiFloatKey::GetValueAtTime('),
    ANIM + 'nifloatinterpolator.cpp': (
        'const NiRTTI* NiFloatInterpolator::GetRTTI(', 'void NiFloatInterpolator::GetViewerStrings(',
        'void NiFloatInterpolator::CopyMembers(', 'NiObject* NiFloatInterpolator::MakeClone(',
        'bool NiFloatInterpolator::UpdateFloat(',
        'void NiFloatInterpolator::LoadBinary(', 'bool NiFloatInterpolator::RegisterStreamables(',
        'void NiFloatInterpolator::SaveBinary(', 'void NiFloatInterpolator::SetFloatValue(',
        'void NiFloatInterpolator::Collapse(', 'bool NiFloatInterpolator::IsFloatValueSupported(',
        *channel_slots('NiFloatInterpolator')),
    ANIM + 'niboolinterpolator.cpp': (
        'const NiRTTI* NiBoolInterpolator::GetRTTI(', 'void NiBoolInterpolator::GetViewerStrings(',
        'NiBoolInterpolator::NiBoolInterpolator(bool', 'void NiBoolInterpolator::SetPoseValue(',
        'bool NiBoolInterpolator::UpdateBool(',
        'void NiBoolInterpolator::LoadBinary(', 'void NiBoolInterpolator::LinkObject(',
        'bool NiBoolInterpolator::RegisterStreamables(', 'void NiBoolInterpolator::SaveBinary(',
        'bool NiBoolInterpolator::IsBoolValueSupported(', 'NiBoolInterpolator* NiBoolInterpolator::IsNiBoolInterpolator(',
        *channel_slots('NiBoolInterpolator')),
    ANIM + 'nibooltimelineinterpolator.cpp': (
        'NiObject* __cdecl NiBoolInterpolator::CreateObject()',
        'NiObject* __cdecl NiBoolTimelineInterpolator::CreateObject()',
        'NiBoolTimelineInterpolator::NiBoolTimelineInterpolator(NiBoolData*',
        'bool NiBoolTimelineInterpolator::UpdateBool(',
        'void NiBoolTimelineInterpolator::LoadBinary(', 'void NiBoolTimelineInterpolator::LinkObject(',
        'bool NiBoolTimelineInterpolator::RegisterStreamables(', 'void NiBoolTimelineInterpolator::SaveBinary('),
    ANIM + 'niblendquaternioninterpolator.cpp': (
        'inline NiQuaternion& NiQuaternion::operator=(', 'inline void NiQuaternion::SetValues(',
        'NiObject* __cdecl NiBlendQuaternionInterpolator::CreateObject(',
        'NiObject* NiBlendQuaternionInterpolator::MakeClone(',
        'const NiRTTI* NiBlendQuaternionInterpolator::GetRTTI(',
        'bool NiBlendQuaternionInterpolator::IsEqual(', 'void NiBlendQuaternionInterpolator::GetViewerStrings(',
        'void NiBlendQuaternionInterpolator::LoadBinary(', 'void NiBlendQuaternionInterpolator::SaveBinary(',
        'bool NiBlendQuaternionInterpolator::InterpolatorIsCorrectType(',
        'bool NiBlendQuaternionInterpolator::UpdateSingle(', 'bool NiBlendQuaternionInterpolator::BlendValues(',
        'bool NiBlendQuaternionInterpolator::UpdateQuaternion('),
    ANIM + 'nikeybasedinterpolator.cpp': ('bool NiQuaternion::operator!=(',),
    ANIM + 'niquaternioninterpolator.cpp': ('inline bool QuaternionEqual(',),
    ANIM + 'niblendboolinterpolator.cpp': (
        'NiObject* __cdecl NiBlendBoolInterpolator::CreateObject(',
        'NiObject* NiBlendBoolInterpolator::MakeClone(', 'bool NiBlendBoolInterpolator::IsEqual(',
        'const NiRTTI* NiBlendBoolInterpolator::GetRTTI(',
        'void NiBlendBoolInterpolator::GetViewerStrings(',
        'bool NiBlendBoolInterpolator::InterpolatorIsCorrectType(',
        'void NiBlendBoolInterpolator::LoadBinary(', 'void NiBlendBoolInterpolator::SaveBinary('),
    ANIM + 'niblendfloatinterpolator.cpp': (
        'NiObject* __cdecl NiBlendFloatInterpolator::CreateObject(',
        'NiObject* NiBlendFloatInterpolator::MakeClone(', 'bool NiBlendFloatInterpolator::IsEqual(',
        'const NiRTTI* NiBlendFloatInterpolator::GetRTTI(',
        'void NiBlendFloatInterpolator::GetViewerStrings(',
        'NiBlendFloatInterpolator::NiBlendFloatInterpolator(',
        '__forceinline void ReadFloat(', 'void NiBlendFloatInterpolator::LoadBinary(',
        'void NiBlendFloatInterpolator::SaveBinary(',
        'bool NiBlendFloatInterpolator::InterpolatorIsCorrectType('),
    ANIM + 'niblendcolorinterpolator.cpp': (
        'NiObject* __cdecl NiBlendColorInterpolator::CreateObject(',
        'NiObject* NiBlendColorInterpolator::MakeClone(',
        'NiBlendColorInterpolator::NiBlendColorInterpolator(',
        'bool NiBlendColorInterpolator::InterpolatorIsCorrectType(',
        'bool NiBlendColorInterpolator::StoreSingleValue(', 'bool NiBlendColorInterpolator::UpdateBlend(',
        'bool NiBlendColorInterpolator::UpdateColorA(',
        'const NiRTTI* NiBlendColorInterpolator::GetRTTI(', 'bool NiBlendColorInterpolator::IsEqual(',
        'void NiBlendColorInterpolator::GetViewerStrings(',
        'void NiBlendColorInterpolator::LoadBinary(', 'void NiBlendColorInterpolator::SaveBinary('),
    ANIM + 'niblendpoint3interpolator.cpp': (
        'NiObject* __cdecl NiBlendPoint3Interpolator::CreateObject(',
        'NiObject* NiBlendPoint3Interpolator::MakeClone(',
        'bool NiBlendPoint3Interpolator::StoreSingleValue(', 'bool NiBlendPoint3Interpolator::BlendValues(',
        'bool NiBlendPoint3Interpolator::UpdatePoint3(',
        'bool NiBlendPoint3Interpolator::InterpolatorIsCorrectType(',
        'const NiRTTI* NiBlendPoint3Interpolator::GetRTTI(', 'bool NiBlendPoint3Interpolator::IsEqual(',
        'void NiBlendPoint3Interpolator::GetViewerStrings(',
        'void NiBlendPoint3Interpolator::LoadBinary(', 'void NiBlendPoint3Interpolator::SaveBinary('),
    'src/gamebryo2.2/corelibs/nimain/nicolor.cpp': ('void NiColorA::SaveBinary(',),
    'src/fallout_shared/bgsprimitive.cpp': ('bool NiColorA::operator==(', 'bool NiColorA::operator!=('),
    'src/bsshader/imagespaceeffectparam.h': ('NiColorA::NiColorA(',),
    ANIM + 'niblendinterpolator.cpp': (
        'NiBlendInterpolator::~NiBlendInterpolator(',
        'void NiBlendInterpolator::UpdatePriorityData(', 'void NiBlendInterpolator::NormalizeWeights(',
        'const NiRTTI* NiBlendInterpolator::GetRTTI(', 'bool NiBlendInterpolator::IsEqual(',
        'bool NiBlendInterpolator__InterpArrayItem::IsEqual(',
        'void SaveBlendInterpolatorItem(', 'void LoadBlendInterpolatorItem(',
        'bool NiBlendInterpolator::RegisterStreamables(',
        'void NiBlendInterpolator::SaveBinary(', 'void NiBlendInterpolator::SetActiveTimeRange(',
        'void NiBlendInterpolator::ProcessClone('),
    ANIM + 'niblendinterpolator_ehsc_noehsc_variant.cpp': ('NiBlendInterpolator::NiBlendInterpolator(',),
    'src/gamebryo2.2/corelibs/niparticle/nipsysemitterctlr.cpp': (
        'unsigned char NiBlendInterpolator::FindHighestWeightIndex(',
        'float NiBlendInterpolator::GetLastEvaluationTime('),
    ANIM + 'niblendinterpolator_noehsc_variant.cpp': (
        'bool NiBlendInterpolator::GrowInterpolatorArray(',
        'void NiBlendInterpolator::LoadBinary(', 'void NiBlendInterpolator::CopyMembers('),
    ANIM + 'bsblendtreadtransfinterpolator.cpp': (
        'bool NiBlendAccumTransformInterpolator::InterpolatorIsCorrectType(',),
    ANIM + 'niblendaccumtransforminterpolator.cpp': (
        'void AccumItem::ResetRotation(', 'AccumItem::AccumItem()',
        'bool NiQuatTransform::operator==(',
        'NiBlendAccumTransformInterpolator::~NiBlendAccumTransformInterpolator()',
        'NiObject* __cdecl NiBlendAccumTransformInterpolator::CreateObject(',
        'const NiRTTI* NiBlendAccumTransformInterpolator::GetRTTI(',
        'NiObject* NiBlendAccumTransformInterpolator::MakeClone(',
        'void NiBlendAccumTransformInterpolator::CopyMembers(',
        'void NiBlendAccumTransformInterpolator::GetViewerStrings(',
        'bool NiBlendAccumTransformInterpolator::IsEqual(',
        'bool NiBlendAccumTransformInterpolator::GrowInterpolatorArray(',
        'void NiBlendAccumTransformInterpolator::SaveBinary(',
        'void NiBlendAccumTransformInterpolator::LoadBinary('),
    ANIM + 'niquattransform.cpp': (
        'void NiQuatTransform::LoadBinary(', 'void NiQuatTransform::SaveBinary(',
        'void NiQuatTransform::GetViewerStrings('),
    ANIM + 'niquattransform.inl': ('bool NiQuatTransform::IsInvalid(',),
    QUAT: ('inline float NiAbsA6E(', 'void NiQuaternion::Snap(', 'void NiQuaternion::SaveBinary(',
           'void NiQuaternion::LoadBinary(NiStream*', 'void NiQuaternion::MakeUnitLength(',
           'char* NiQuaternion::GetViewerString(', 'void NiColorA::LoadBinary('),
    'src/gamebryo2.2/corelibs/nimain/niquaternion_od_variant.cpp': (
        'void NiQuaternion::ToRotationMatrix(NiMatrix3&', 'void NiQuaternion::ToRotationMatrix(NiMatrix3*'),
    'src/fallout_shared/bgsdecalmanager.cpp': ('void NiMatrix3::SetCol(unsigned int uiIndex, float',),
}


def blend_viewer_bodies():
    """The blend viewer and its two live manager slots are shared by all blend fixtures."""
    manager = ANIM + 'nicontrollermanager.cpp'
    return '\n'.join((
        '#include "NiControllerManager.h"',
        '#include "NiControllerSequenceItem.h"',
        '#include "NiBlendViewer.h"',
        '#include "NiViewerStrings.h"',
        section(manager, 'NiControllerManager* NiBlendViewer::current', end=';'),
        section(manager, 'NiControllerManager* NiBlendViewer::previous', end=';'),
        section(manager, 'NiControllerSequence* NiControllerManager::FindSequenceForInterpolator('),
        section(ANIM + 'niblendinterpolator.cpp', 'void NiBlendInterpolator::GetViewerStrings('),
    ))


def pos_data_bodies():
    """Win32 position factory, stream dispatch and actual position track callbacks."""
    stage = 'src/staging/blk_00a20000_o2.cpp'
    return '\n'.join((
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiPosData::ms_RTTI(', end=';'),
        selected_bodies(ROOT, {
            ANIM + 'niposkey.cpp': ('bool __cdecl NiNoInterp::EqualPosition(',),
            stage: (
                'bool __cdecl Object_AreDataEqual_Thunk(', 'void TCBPositionKey::NiTCBPosKey_CalculateDVals(',
                *(f'void NiTrackStream::{name}Position(' for name in ('Read', 'Write', 'ReadTCB', 'WriteTCB')),
                *(f'void* __cdecl NiTrackSampling::{name}{mode}Position('
                  for name in ('Allocate', 'Load') for mode in ('Basic', 'Bezier', 'TCB')),
                *(f'void __cdecl NiTrackSampling::Save{mode}Position(' for mode in ('Basic', 'Bezier', 'TCB')),
                *(f'void __cdecl NiTrackSampling::Fill{mode}Position(' for mode in ('Bezier', 'TCB')),
                *(f'bool __cdecl NiTrackSampling::Equal{mode}Position(' for mode in ('Bezier', 'TCB'))),
            ANIM + 'nipathinterpolator.cpp': ('const NiRTTI* NiPosData::GetRTTI(',),
            ANIM + 'niposdata.cpp': (
                'NiObject* __cdecl NiPosData::CreateObject(', 'NiPosData::~NiPosData()',
                'void NiPosData::SetKeys(', 'void NiPosData::ReplaceAnim(',
                'void NiPosData::LoadBinary(', 'void NiPosData::SaveBinary(',
                'bool NiPosData::IsEqual(', 'void NiPosData::GetViewerStrings('),
        }),
    ))


def rot_data_bodies():
    """Use the registered linear, STEP and Euler storage with real stream and sequence copies."""
    stage = 'src/staging/blk_00a20000_o2.cpp'
    return '\n'.join((
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiRotData::ms_RTTI(', end=';'),
        selected_bodies(ROOT, {
            'src/staging/blk_00a60000_o2.cpp': ('NiQuaternion NiQuaternion::Negate()',),
            'src/staging/blk_00a40000_o2_noehsc_variant.cpp': ('void NiObject::ResolveObjectPointer(',),
            ANIM + 'nianimationkey.cpp': ('void NiAnimationKey::CopySequence(',),
            ANIM + 'nieulerrotkey.cpp': ('void FnvKeys::EulerKey::SetChannelValues(',),
            ANIM + 'nitransformdata.cpp': ('void FnvKeys::EulerKey::ClearFloatKeys(',),
            stage: (
                'inline float NiQuaternion::Dot(', 'NiQuaternion NiQuaternion::ScaleFourComponents(',
                'void __cdecl NiTrackSampling::CopyFourComponentKey(', 'void NiTrackSampling::FillRotations(',
                'void __cdecl NiTrackSampling::FillLinearOrStepRotation(',
                'bool __cdecl NiNoInterp::EqualRotation(', 'bool __cdecl Object_ForwardCall_00a2d680(',
                'void NiTrackStream::ReadTime(', 'void NiTrackStream::WriteTime(',
                'void NiTrackStream::ReadFour(', 'void NiTrackStream::WriteRotation(',
                'void __cdecl NiTrackSampling::SaveBasicRotation('),
            'src/staging/blk_00a20000_o2_noehsc_variant.cpp': (
                'void* __cdecl NiTrackSampling::AllocateBasicRotation(',
                'void* __cdecl NiTrackSampling::LoadBasicRotation('),
            'src/gamebryo2.2/corelibs/nimain/nistream.cpp': ('NiObject* __cdecl NiRotData::CreateObject(',),
            ANIM + 'nirotdata.cpp': (
                'NiRotData::~NiRotData()', 'const NiRTTI* NiRotData::GetRTTI(',
                'void NiRotData::SetKeys(', 'void NiRotData::GetSequenceData(',
                'void NiRotData::LoadBinary(', 'void NiRotData::SaveBinary(',
                'bool NiRotData::IsEqual(', 'void NiRotData::GetViewerStrings('),
        }),
    ))


def path_bodies():
    path = ANIM + 'nipathinterpolator.cpp'
    stage = 'src/staging/blk_00a20000_o2.cpp'
    return '\n'.join((
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiPathInterpolator::ms_RTTI(', end=';'),
        section(path, 'static const float kNegMax =', end=';'),
        section(path, 'static const float kInvalidValue =', end=';'),
        section(path, 'struct MyPosKey', 'static __forceinline MyPosKey* GetKey('),
        section(path, 'inline void NiPathInterpolator::SetBit(', 'inline bool NiPathInterpolator::TimeHasChanged(', end='}'),
        section(ANIM + 'niposkey.cpp', 'inline PointStorage ScaleCurveVector(', 'void __cdecl ComputeFrenetFrame('),
        section('src/fallout_shared/tesobjectweap.cpp', 'void __cdecl NiSinCos_004169a0(float fRadians,'),
        section('src/gamebryo2.2/corelibs/nimain/console/nimatrix3.inl', 'void NiMatrix3::MakeRotation(float fAngle,float x,'),
        selected_bodies(ROOT, {
            ANIM + 'nikeybasedinterpolator_o2_variant.cpp': ('NiAnimationKey* NiKeyBasedInterpolator::GetKeyAt(',),
            stage: ('NiPathInterpolator::~NiPathInterpolator()', 'void NiPathInterpolator::SetConstantVelocityData(',
                    'float NiPathInterpolator::PathSpeed(', 'void __cdecl NiLinPosKey_InterpolateD1(',
                    'void __cdecl NiLinPosKey_Interpolate(', 'void __cdecl NiNoInterp::Position(',
                    'void __cdecl NiStepPosKey_Interpolate(', 'void __cdecl NiStepPosKey_InterpolateD1(',
                    'void __cdecl NiBezPosKey_Interpolate(', 'void __cdecl NiTCBPosKey_Interpolate(',
                    'void __cdecl NiBezPosKey_InterpolateD1(', 'void __cdecl NiBezPosKey_InterpolateD2(',
                    'void __cdecl NiTCBPosKey_InterpolateD1(', 'void __cdecl NiTCBPosKey_InterpolateD2('),
            'src/staging/blk_00a20000_o2_decl_variant.cpp': ('float __cdecl NiNoInterp::Curvature(',),
            'src/staging/blk_00a20000_od_o2_nood_variant.cpp': (
                'template<class Key, class Derivative>', 'float __cdecl NiBezPosKey_ComputeMaxCurvature(',
                'float __cdecl NiTCBPosKey_ComputeMaxCurvature('),
            ANIM + 'nirotkey.cpp': ('float NiPathInterpolator::CalcTotalLength(',),
            ANIM + 'nigeommorphercontroller.cpp': ('float NiPathInterpolator::PathLength(',),
            'src/staging/blk_00580000_od.cpp': ('bool NiPathInterpolator::GetFollow(',),
            path: (
                'template <class T> static __forceinline void IncrementPathPointer(',
                'template <class T> static void AssignPathPointer(',
                '__declspec(noinline) NiPathInterpolator::NiPathInterpolator(',
                'NiObject* __cdecl NiPathInterpolator::CreateObject(',
                'const NiRTTI* NiPathInterpolator::GetRTTI(',
                'bool NiPathInterpolator::IsTransformValueSupported(', 'NiPoint3 NiPathInterpolator::GenPathInterp(',
                'void __thiscall NiPathInterpolator::CalcRefFrame(', 'void NiPathInterpolator::GetPercentLoc(',
                'void NiPathInterpolator::GetInterpolatorTimeRange(',
                'void NiPathInterpolator::LoadBinary(', 'void NiPathInterpolator::LinkObject(',
                'void NiPathInterpolator::SaveBinary(', 'bool NiPathInterpolator::RegisterStreamables(',
                'bool NiPathInterpolator::IsEqual(', 'void NiPathInterpolator::ProcessClone(',
                'void NiPathInterpolator::GetViewerStrings(', *channel_slots('NiPathInterpolator')),
        }),
    ))


def bool_data_bodies():
    """Production binary/lifetime vtable for both Win32 animation tests."""
    return '\n'.join((
        section(ANIM + 'nibooldata_decls.h', 'namespace NiBoolTrack'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiBoolData::ms_RTTI(', end=';'),
        selected_bodies(ROOT, {
            'src/staging/blk_00a40000_o2.cpp': ('NiObject* __cdecl NiBoolData::CreateObject(',),
            'src/gamebryo2.2/corelibs/niparticle/nipsysemitterctlr.cpp': (
                'NiBoolData::~NiBoolData()', 'const NiRTTI* NiBoolData::GetRTTI('),
            ANIM + 'nibooldata.cpp': (
                'void NiBoolData::ReplaceAnim(', 'void NiBoolData::LoadBinary(', 'void NiBoolData::SaveBinary(',
                'bool NiBoolData::IsEqual(', 'void NiBoolData::GetViewerStrings('),
        }),
    ))


def run(reuse_headers):
    cl, env = find_msvc('x86')
    OUT.mkdir(parents=True, exist_ok=True)
    sources = OUT / 'sources'
    support = ROOT / 'tools/x64'
    providers = ('NiObject', 'NiRefObject', 'NiMemObject', 'NiViewerStrings', 'NiRTTI',
                 'NiStreamGroup', 'NiStrings', 'NiMatrix3', 'NiPoint3', 'NiPoint3Length')
    libs = [BUILD / (name + '.lib') for name in providers]
    if not all(lib.is_file() for lib in libs):
        raise SystemExit('Run tools/build_niobject.py before the blend stream test')
    if not reuse_headers:
        prepare_selected_tree(ROOT, sources, [ANIM + 'niblendinterpolator.cpp'], 'x86')
    # SaveStream checks the scene root type. Include the descriptor from the
    # real node provider; NiObject.lib already owns its parent descriptor.
    constants = [section('tools/x64/fnv_native_node.inl', 'const NiRTTI FnvStartup::NiAVObjectRTTI(', end=';')]
    for name, unit in (('NiInterpolator', 'niinterpolator'), ('NiKeyBasedInterpolator', 'nikeybasedinterpolator_o2_variant')):
        constants.append(section(ANIM + unit + '.cpp', 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
        constants.append(section(ANIM + unit + '.cpp', name + '::~' + name + '()', end=';'))
    constants.append(section(ANIM + 'niinterpolator.cpp', 'const unsigned char NiInterpolator::INVALID_BOOL', end=';'))
    constants.append(section(ANIM + 'niinterpolator.cpp', 'const float NiInterpolator::INVALID_FLOAT', end=';'))
    constants.append(section('src/staging/blk_00a20000_o2.cpp', 'inline NiFloatInterpolator::NiFloatInterpolator()', end='{}'))
    constants.append(section(ANIM + 'nifloatinterpolator.cpp',
                             'NiFloatInterpolator::NiFloatInterpolator(NiFloatData*', end='{}'))
    constants.append(section(ANIM + 'nifloatinterpolator.cpp',
                             'NiFloatInterpolator::NiFloatInterpolator(float', end='{}'))
    constants.append(section('src/fallout_shared/tesimagespacemodifier.cpp',
                             'NiFloatInterpolator::~NiFloatInterpolator()', end=';'))
    constants.append(section(ANIM + 'niblendcolorinterpolator.cpp',
                             'NiBlendColorInterpolator::~NiBlendColorInterpolator()', end=';'))
    constants.append(section(ANIM + 'niblendpoint3interpolator.cpp',
                             'NiBlendPoint3Interpolator::NiBlendPoint3Interpolator(', end='{}'))
    constants.append(section(ANIM + 'niblendpoint3interpolator.cpp',
                             'NiBlendPoint3Interpolator::~NiBlendPoint3Interpolator()', end=';'))
    constants.append(section(ANIM + 'niblendinterpolator.cpp', 'const float NiBlendInterpolator::INVALID_TIME', end=';'))
    for name in ('NiBoolInterpolator', 'NiFloatInterpolator', 'NiBlendInterpolator',
                 'NiBlendBoolInterpolator', 'NiBlendFloatInterpolator', 'NiBlendColorInterpolator',
                 'NiBlendPoint3Interpolator', 'NiBlendQuaternionInterpolator', 'NiBlendAccumTransformInterpolator'):
        constants.append(section(ANIM + name.lower() + '.cpp', 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
    constants.append(section(ANIM + 'niblendinterpolator_noehsc_variant.cpp',
                             'unsigned char NiBlendInterpolator::ms_ucArrayGrowBy', end=';'))
    # Use the generated Win32 atomic call names for slot assignment.
    constants.append(section(ANIM + 'niblendinterpolator.cpp',
                             'NiBlendInterpolator__InterpArrayItem& NiBlendInterpolator__InterpArrayItem::operator=('))
    constants.append(section(ANIM + 'niblendinterpolator.cpp', 'unsigned char NiBlendInterpolator::AddInterpolatorItem('))
    constants.append(section(ANIM + 'niblendinterpolator.cpp', 'void NiBlendInterpolator::RemoveInterpolatorAt('))
    constants.append(section(QUAT, 'constexpr NiQuaternion NiQuaternion::IDENTITY(', end=';'))
    constants.append(section(ANIM + 'niquattransform.inl', 'NiQuatTransform::NiQuatTransform()', end='{}'))
    constants.append(section('src/gamebryo2.2/corelibs/nimain/console/nimatrix3.cpp',
                             '__forceinline NiPoint3::NiPoint3(float', end='{}'))
    constants.append(section('src/gamebryo2.2/corelibs/nimain/console/nimatrix3.cpp',
                             'inline bool NiPoint3::operator==(const NiPoint3& other) const'))
    constants.append(section(ANIM + 'niblendquaternioninterpolator.cpp',
                             'inline NiQuaternion::NiQuaternion()', end='{}'))
    constants.append(section(ANIM + 'niblendquaternioninterpolator.cpp',
                             'NiBlendQuaternionInterpolator::NiBlendQuaternionInterpolator(', end='{}'))
    for args in (')', 'bool '):
        constants.append(section(ANIM + 'niblendaccumtransforminterpolator.cpp',
                                 'NiBlendAccumTransformInterpolator::NiBlendAccumTransformInterpolator(' + args,
                                 end='{}'))
    constants.append(section(ANIM + 'nipoint3interpcontroller.cpp',
                             'NiBoolInterpolator::NiBoolInterpolator(NiBoolData*', end='{}'))
    constants.append(section(ANIM + 'niboolinterpolator.cpp',
                             'NiBoolInterpolator::NiBoolInterpolator() throw()', end='{}'))
    for name in ('NiPoint3 NiInterpolator::INVALID_POINT3', 'NiColorA NiInterpolator::INVALID_COLOR',
                 'NiQuaternion NiInterpolator::INVALID_QUATERNION'):
        constants.append(section(ANIM + 'niinterpolator.cpp', 'constexpr ' + name + '(', end=';'))
    for path, name in ((QUAT, 'g_fSnapEpsilonA6E'), (ANIM + 'niquattransform.cpp', 'kInvalidTransformValue')):
        declaration, = (line for line in (ROOT / path).read_text(encoding='latin1').splitlines()
                        if line.startswith('static ') and f'float {name} =' in line)
        constants.append(declaration)
    constants.append(bool_data_bodies())
    constants.append(path_bodies())
    constants.append(rot_data_bodies())
    constants.append(pos_data_bodies())
    constants.append(section(ANIM + 'niboolkey.cpp', 'unsigned char __cdecl NiTrackSampling::SampleBool('))
    constants.append(section('src/staging/blk_00a20000_o2.cpp', 'void __cdecl NiTrackSampling::InterpolateStepBool('))
    constants.append(section('src/gamebryo2.2/corelibs/niparticle/nipsysemitterctlr.cpp',
                             'void NiBoolInterpolator::SetAnimationKeys('))
    constants.append(blend_viewer_bodies())
    constants.append(section('src/staging/blk_00a20000_o2.cpp', 'void* __cdecl NiTrackSampling::AllocateStepBool('))
    constants.append(section('src/staging/blk_00a20000_o2.cpp', 'void NiStepPosKey_DeleteArray('))
    (OUT / 'blend_stream_bodies.inl').write_text(
        '\n'.join((*constants, selected_bodies(ROOT, PARTS), selected_bodies(ROOT, SCALAR_BLEND_UPDATES),
                   selected_bodies(ROOT, ACCUM_UPDATES))),
        encoding='latin1')
    image = OUT / 'blend-stream.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
        '/FI' + str(sources / 'include/fnv_x64.h'),
        '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(sources / 'include'), '/I' + str(sources / ANIM),
        '/I' + str(OUT), str(support / 'blend_stream_smoke.cpp'),
        *(str(support / (name + '.cpp')) for name in (
            'fnv_native_nistream', 'fnv_native_nistream_load', 'fnv_native_nistream_strings',
            'fnv_native_global_new')),
        *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 blend test executable')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', action='store_true', help='Reuse the existing native test header tree')
    run(parser.parse_args().reuse_headers)
