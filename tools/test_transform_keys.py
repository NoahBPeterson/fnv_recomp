#!/usr/bin/env python3
"""Win32 transform track, ownership and rotation regression after tools/build_niobject.py."""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import time

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_blend_stream import ANIM, PARTS as BLEND, QUAT, SCALAR_BLEND_UPDATES, bool_data_bodies, channel_slots, blend_viewer_bodies
from test_pass_pool import section
from x64_sources import prepare_selected_tree


DATA = ANIM + 'nitransformdata.cpp'
INTERP = ANIM + 'nitransforminterpolator.cpp'
CTRL = ANIM + 'nitransformcontroller_o2_variant.cpp'
FACTORY = ANIM + 'nitransformcontroller_o2_nood_variant.cpp'
TIME = 'src/gamebryo2.2/corelibs/nimain/nitimecontroller.cpp'
SINGLE = ANIM + 'nisingleinterpcontroller.cpp'
BASE = ANIM + 'niinterpcontroller.cpp'
MAIN = 'src/gamebryo2.2/corelibs/nimain/'
POSITION = 'src/staging/blk_00a20000_o2.cpp'
ROTATION = 'src/staging/blk_00a20000_o2_noehsc_variant.cpp'
BLEND_BASE = ANIM + 'niblendinterpolator.cpp'
BLEND_FLOAT = ANIM + 'niblendfloatinterpolator.cpp'
BLEND_COLOR = ANIM + 'niblendcolorinterpolator.cpp'
BLEND_POINT3 = ANIM + 'niblendpoint3interpolator.cpp'
PARTS = {
    path: BLEND[path] for path in (
        'src/staging/blk_00a40000_o2.cpp', ANIM + 'niinterpolator.cpp',
        BLEND_BASE, BLEND_COLOR, BLEND_POINT3, ANIM + 'niblendinterpolator_ehsc_noehsc_variant.cpp',
        ANIM + 'niblendinterpolator_noehsc_variant.cpp',
        'src/bsshader/imagespaceeffectparam.h', 'src/gamebryo2.2/corelibs/nimain/nicolor.cpp',
        ANIM + 'nikeybasedinterpolator_o2_variant.cpp', ANIM + 'niquattransform.inl')
}
PARTS.update({
    TIME: (
        'void NiTimeController::LoadBinary(', 'void NiTimeController::LinkObject(', 'void __cdecl NiNoInterp::Color(',
        'bool NiTimeController::DontDoUpdate(', 'bool NiTimeController::IsEqual(',
        'bool NiTimeController::RegisterStreamables(', 'void NiTimeController::SaveBinary('),
    BASE: ('void NiInterpController::AdvanceControllerTime(',
           'void NiInterpController::LoadBinary(', 'void NiInterpController::LinkObject(',
           'const char* NiInterpController::GetControllerID('),
    SINGLE: ('void NiSingleInterpController::LinkObject(', 'bool NiSingleInterpController::TargetIsRequiredType(',
             'bool NiSingleInterpController::RegisterStreamables(', 'void NiSingleInterpController::SaveBinary(',
             'bool NiSingleInterpController::IsEqual(', 'void NiSingleInterpController::GetViewerStrings('),
    CTRL: ('const NiRTTI* NiTransformController::GetRTTI(', 'void NiTransformController::LoadBinary(',
           'bool NiTransformController::RegisterStreamables(', 'void NiTransformController::SaveBinary(',
           'void NiTransformController::GetViewerStrings(', 'static NiQuatTransform TransformControllerPose(',
           'NiInterpolator* NiTransformController::GetInterpolatorAtIndex(',
           'void NiTransformController::SetInterpolatorForTarget(', 'void NiTransformInterpolator::SetPoseValue(',
           'bool NiTransformController::ControlsTransform(', 'void NiTransformController::Update('),
    FACTORY: ('NiObject* __cdecl NiTransformController::CreateObject(', 'bool NiTransformController::IsEqual(',
              'void NiTransformController::LinkObject(', 'NiObject* NiTransformController::MakeClone('),
    ANIM + 'niviscontroller.cpp': ('bool NiTransformController::TargetIsRequired(',),
    ANIM + 'niextradatacontroller.cpp': (
        'static void ReadControllerName(', 'void NiExtraDataController::LoadBinary(',
        'void NiExtraDataController::PostLinkObject('),
    MAIN + 'niobjectnet.cpp': ('void NiExtraDataController::RefreshExtraData(',),
    ANIM + 'nifloatextradatacontroller.cpp': (
        'void NiColorExtraDataController::LoadBinary(', 'void NiColorExtraDataController::LinkObject('),
    ANIM + 'nicolorextradatacontroller.cpp': (
        'NiBlendInterpolator* NiColorExtraDataController::GetBlendInterpolator(',
        'bool NiColorExtraDataController::ControlsTransform('),
    ANIM + 'nifloatsextradatacontroller.cpp': (
        'void NiFloatsExtraDataController::LoadBinary(',
        'NiInterpolator* NiFloatsExtraDataController::GetInterpolatorAtIndex(',
        'void NiFloatsExtraDataController::SetInterpolatorForTarget(',
        'NiBlendInterpolator* NiFloatsExtraDataController::GetBlendInterpolator(',
        'bool NiFloatsExtraDataController::ControlsTransform('),
    BLEND_FLOAT: BLEND[BLEND_FLOAT] + SCALAR_BLEND_UPDATES[BLEND_FLOAT],
    MAIN + 'nifloatsextradata.cpp': ('float __thiscall NiFloatsExtraData::GetValueAt(',),
    ANIM + 'nifloatsextradatapoint3controller.cpp': ('void NiFloatsExtraDataPoint3Controller::LoadBinary(',),
    QUAT: ('void NiColorA::LoadBinary(', 'void NiQuaternion::MakeUnitLength()', 'inline float QuaternionSqrt(',
           'inline float NiAbsA6E(', 'void NiQuaternion::Snap(', 'void NiQuaternion::SaveBinary(',
           'char* NiQuaternion::GetViewerString(', 'const NiRTTI* NiBSplineTransformInterpolator::GetRTTI(',
           'void NiQuaternion::FromRotationMatrix(const NiMatrix3&',
           'float NiQuaternion::CalculateSlerpWeight(', 'static inline float isqrt_approx_in_neighborhood(',
           'void NiQuaternion::FastNormalize(', 'void NiQuaternion::Slerp(', 'void NiQuaternion::Squad(',
           'inline float NiACos(', 'inline float NiSin(', 'inline float NiAbs(',
           'NiQuaternion NiQuaternion::Log(', 'NiQuaternion NiQuaternion::Intermediate('),
    'src/staging/blk_00a80000_o2.cpp': ('NiQuaternion NiQuaternion::Exp(',
                                     'void NiCompUtility_DecompressFloatArray('),
    'src/staging/blk_00a40000_o2.cpp': BLEND['src/staging/blk_00a40000_o2.cpp'] + (
        'void NiFloatInterpolator::SetKeys(',
        'NiObject* __cdecl NiBSplineData::CreateObject(', 'NiObject* __cdecl NiBSplineFloatInterpolator::CreateObject(',
        'void NiBSplineFloatInterpolator::CopyMembers('),
    ANIM + 'nioldanimationconverter.cpp': (
        'void NiPoint3Interpolator::SetKeys(', 'void __cdecl CopyControllerSettings('),
    ANIM + 'nifloatdata.cpp': ('void NiFloatData::SetKeys(',),
    ANIM + 'nifloatinterpolator.cpp': BLEND[ANIM + 'nifloatinterpolator.cpp'],
    ANIM + 'nicolordata.inl': ('NiColorData::NiColorData()',),
    'src/fallout_shared/tesimagespacemodifier.cpp': (
        'const NiRTTI* NiColorData::GetRTTI(', 'void NiColorInterpolator::SetColorData('),
    'src/fallout_shared/bgsprimitive.cpp': BLEND['src/fallout_shared/bgsprimitive.cpp'],
    'src/staging/blk_00a40000_o2_noehsc_variant.cpp': ('void NiObject::ResolveObjectPointer(',),
    ANIM + 'nicolorinterpolator.inl': ('void NiColorInterpolator::ReplaceKeys(',),
    ANIM + 'nigeommorphercontroller.cpp': (
        'NiAnimationKey::KeyContent NiColorInterpolator::GetKeyContent(',
        'unsigned int NiColorInterpolator::GetColorKeyCount(',
        'NiAnimationKey::KeyType NiColorInterpolator::GetKeyType(',
        'unsigned char NiColorInterpolator::GetColorKeySize(',
        'bool NiColorInterpolator::GetChannelPosed('),
    ANIM + 'nicolorinterpolator.cpp': (
        'NiColorInterpolator::NiColorInterpolator(NiColorData*', 'NiColorInterpolator::NiColorInterpolator(NiColorA ',
        'NiObject* __cdecl NiColorInterpolator::CreateObject(',
        'const NiRTTI* NiColorInterpolator::GetRTTI(', 'NiObject* NiColorInterpolator::MakeClone(',
        'void NiColorInterpolator::CopyMembers(', 'void NiColorInterpolator::SetColorValue(',
        'void NiColorInterpolator::LoadBinary(', 'void NiColorInterpolator::LinkObject(',
        'bool NiColorInterpolator::RegisterStreamables(', 'void NiColorInterpolator::SaveBinary(',
        'bool NiColorInterpolator::IsEqual(', 'void NiColorInterpolator::GetViewerStrings(',
        'bool NiColorInterpolator::UpdateColorA(', 'bool NiColorInterpolator::IsColorAValueSupported(',
        'void NiColorInterpolator::Collapse(', 'void NiColorInterpolator::SetActiveTimeRange(',
        'NiInterpolator* NiColorInterpolator::CloneForTimeRange(',
        'unsigned short NiColorInterpolator::GetKeyChannelCount(', 'NiAnimationKey* NiColorInterpolator::GetChannelKeys('),
    ANIM + 'nicolordata.cpp': (
        'NiColorData::~NiColorData()', 'NiObject* __cdecl NiColorData::CreateObject(',
        'void NiColorData::GuaranteeKeysAtStartAndEnd(', 'void NiColorData::GetSequenceData(',
        'void NiColorData::ReplaceAnim(', 'void NiColorData::LoadBinary(', 'void NiColorData::SaveBinary(',
        'bool NiColorData::IsEqual(', 'void NiColorData::GetViewerStrings('),
    ANIM + 'nipathinterpolator.cpp': ('const NiRTTI* NiPosData::GetRTTI(',),
    ANIM + 'niposdata.cpp': (
        'NiObject* __cdecl NiPosData::CreateObject(', 'NiPosData::~NiPosData()',
        'void NiPosData::SetKeys(', 'void NiPosData::ReplaceAnim(',
        'void NiPosData::GuaranteeKeysAtStartAndEnd(', 'void NiPosData::GetSequenceData(',
        'void NiPosData::LoadBinary(', 'void NiPosData::SaveBinary(',
        'bool NiPosData::IsEqual(', 'void NiPosData::GetViewerStrings('),
    ANIM + 'nipoint3interpolator.cpp': (
        'NiPoint3Interpolator::NiPoint3Interpolator(NiPosData*',
        'NiPoint3Interpolator::NiPoint3Interpolator(NiPoint3 ',
        'NiObject* __cdecl NiPoint3Interpolator::CreateObject(',
        'const NiRTTI* NiPoint3Interpolator::GetRTTI(', 'NiObject* NiPoint3Interpolator::MakeClone(',
        'void NiPoint3Interpolator::CopyMembers(', 'void NiPoint3Interpolator::SetPoseValue(',
        'void NiPoint3Interpolator::LoadBinary(', 'void NiPoint3Interpolator::LinkObject(',
        'bool NiPoint3Interpolator::RegisterStreamables(', 'void NiPoint3Interpolator::SaveBinary(',
        'bool NiPoint3Interpolator::IsEqual(', 'void NiPoint3Interpolator::GetViewerStrings(',
        'bool NiPoint3Interpolator::UpdatePoint3(', 'bool NiPoint3Interpolator::IsPoint3ValueSupported(',
        'void NiPoint3Interpolator::Collapse(', 'void NiPoint3Interpolator::SetActiveTimeRange(',
        'NiInterpolator* NiPoint3Interpolator::CloneForTimeRange(', *channel_slots('NiPoint3Interpolator')),
    ANIM + 'nibsplinecolorinterpolator.cpp': (
        'NiObject* __cdecl NiBSplineColorInterpolator::CreateObject(',
        'const NiRTTI* NiBSplineColorInterpolator::GetRTTI(',
        'NiObject* NiBSplineColorInterpolator::MakeClone(',
        'void NiBSplineColorInterpolator::LoadBinary(',
        'bool NiBSplineColorInterpolator::RegisterStreamables(',
        'void NiBSplineColorInterpolator::SaveBinary(',
        'bool NiBSplineColorInterpolator::IsEqual(',
        'void NiBSplineColorInterpolator::GetViewerStrings(',
        'bool NiBSplineColorInterpolator::UpdateColorA(',
        'bool NiBSplineColorInterpolator::IsColorAValueSupported(',
        'unsigned short NiBSplineColorInterpolator::GetChannelCount(',
        'unsigned int NiBSplineColorInterpolator::GetDimension(',
        'unsigned int NiBSplineColorInterpolator::GetDegree(',
        'bool NiBSplineColorInterpolator::GetChannelPosed(',
        'unsigned int NiBSplineColorInterpolator::GetChannelHandle(',
        'void NiBSplineColorInterpolator::SetControlPointHandle('),
    ANIM + 'nibsplinecompcolorinterpolator.cpp': (
        'void NiBSplineColorInterpolator::CopyMembers(',
        'NiBSplineCompColorInterpolator::NiBSplineCompColorInterpolator(',
        'NiObject* __cdecl NiBSplineCompColorInterpolator::CreateObject(',
        'const NiRTTI* NiBSplineCompColorInterpolator::GetRTTI(',
        'NiObject* NiBSplineCompColorInterpolator::MakeClone(',
        'bool NiBSplineCompColorInterpolator::IsEqual(',
        'void NiBSplineCompColorInterpolator::LoadBinary(',
        'bool NiBSplineCompColorInterpolator::RegisterStreamables(',
        'void NiBSplineCompColorInterpolator::SaveBinary(',
        'void NiBSplineCompColorInterpolator::GetViewerStrings(',
        'bool NiBSplineCompColorInterpolator::IsCompressed(',
        'bool NiBSplineCompColorInterpolator::UpdateColorA('),
    ANIM + 'nibsplinepoint3interpolator.cpp': (
        'NiBSplinePoint3Interpolator::NiBSplinePoint3Interpolator(',
        'NiObject* __cdecl NiBSplinePoint3Interpolator::CreateObject(',
        'const NiRTTI* NiBSplinePoint3Interpolator::GetRTTI(',
        'void NiBSplinePoint3Interpolator::CopyMembers(',
        'NiObject* NiBSplinePoint3Interpolator::MakeClone(',
        'void NiBSplinePoint3Interpolator::LoadBinary(',
        'void NiBSplinePoint3Interpolator::SaveBinary(',
        'bool NiBSplinePoint3Interpolator::IsEqual(',
        'void NiBSplinePoint3Interpolator::GetViewerStrings(',
        'bool NiBSplinePoint3Interpolator::UpdatePoint3(',
        'bool NiBSplinePoint3Interpolator::IsPoint3ValueSupported(',
        'unsigned short NiBSplinePoint3Interpolator::GetChannelCount(',
        'unsigned int NiBSplinePoint3Interpolator::GetDimension(',
        'unsigned int NiBSplinePoint3Interpolator::GetDegree(',
        'bool NiBSplinePoint3Interpolator::GetChannelPosed(',
        'unsigned int NiBSplinePoint3Interpolator::GetChannelHandle(',
        'void NiBSplinePoint3Interpolator::SetControlPointHandle('),
    ANIM + 'nibsplinecomppoint3interpolator.cpp': (
        'NiBSplineCompPoint3Interpolator::NiBSplineCompPoint3Interpolator(',
        'NiObject* __cdecl NiBSplineCompPoint3Interpolator::CreateObject(',
        'const NiRTTI* NiBSplineCompPoint3Interpolator::GetRTTI(',
        'NiObject* NiBSplineCompPoint3Interpolator::MakeClone(',
        'bool NiBSplineCompPoint3Interpolator::IsEqual(',
        'void NiBSplineCompPoint3Interpolator::LoadBinary(',
        'void NiBSplineCompPoint3Interpolator::SaveBinary(',
        'void NiBSplineCompPoint3Interpolator::GetViewerStrings(',
        'bool NiBSplineCompPoint3Interpolator::IsCompressed(',
        'bool NiBSplineCompPoint3Interpolator::UpdatePoint3('),
    ANIM + 'nibsplinefloatinterpolator.cpp': (
        'const NiRTTI* NiBSplineFloatInterpolator::GetRTTI(',
        'NiObject* NiBSplineFloatInterpolator::MakeClone(',
        'void NiBSplineFloatInterpolator::LoadBinary(',
        'void NiBSplineFloatInterpolator::SaveBinary(',
        'bool NiBSplineFloatInterpolator::IsEqual(',
        'void NiBSplineFloatInterpolator::GetViewerStrings(',
        'bool NiBSplineFloatInterpolator::UpdateFloat(',
        'bool NiBSplineFloatInterpolator::IsFloatValueSupported(',
        'unsigned short NiBSplineFloatInterpolator::GetChannelCount(',
        'unsigned int NiBSplineFloatInterpolator::GetDimension(',
        'unsigned int NiBSplineFloatInterpolator::GetDegree(',
        'bool NiBSplineFloatInterpolator::GetChannelPosed(',
        'unsigned int NiBSplineFloatInterpolator::GetChannelHandle(',
        'void NiBSplineFloatInterpolator::SetControlPointHandle('),
    ANIM + 'nibsplinecompfloatinterpolator.cpp': (
        'NiBSplineFloatInterpolator::NiBSplineFloatInterpolator(',
        'NiBSplineCompFloatInterpolator::NiBSplineCompFloatInterpolator(',
        'NiObject* __cdecl NiBSplineCompFloatInterpolator::CreateObject(',
        'const NiRTTI* NiBSplineCompFloatInterpolator::GetRTTI(',
        'NiObject* NiBSplineCompFloatInterpolator::MakeClone(',
        'bool NiBSplineCompFloatInterpolator::IsEqual(',
        'void NiBSplineCompFloatInterpolator::LoadBinary(',
        'void NiBSplineCompFloatInterpolator::SaveBinary(',
        'void NiBSplineCompFloatInterpolator::GetViewerStrings(',
        'bool NiBSplineCompFloatInterpolator::IsCompressed(',
        'bool NiBSplineCompFloatInterpolator::UpdateFloat('),
    'src/unmapped/nibsplinebasis.cpp': ('template<> void BSplineBasis<float, 3>::ComputeBasisWeights(',
                                        'const NiRTTI* NiBSplineData::GetRTTI('),
    ANIM + 'nibsplinebasisdata.cpp': ('NiBSplineColorInterpolator::NiBSplineColorInterpolator(',
                                      'template <class T> inline void NiBinaryStream::ReadScalar(',
                                      'void NiBSplineBasisData::LoadBinary(',
                                      'bool NiBSplineBasisData::IsEqual(', 'const NiRTTI* NiBSplineBasisData::GetRTTI(',
                                      'void NiBSplineBasisData::GetViewerStrings(', 'NiObject* NiBSplineBasisData::MakeClone(',
                                      'NiObject* __cdecl NiBSplineBasisData::CreateObject(',
                                      'template <class T> inline void WriteScalar(', 'void NiBSplineBasisData::SaveBinary('),
    ANIM + 'nibsplinedata.cpp': ('inline unsigned int* ComponentSize(',
                                 'NiBSplineData::~NiBSplineData()', 'bool NiBSplineData::IsEqual(',
                                 'template <class T> inline void WriteSplineValue(',
                                 'void NiBSplineData::SaveBinary(', 'void NiBSplineData::GetViewerStrings(',
                                 'void NiBSplineData::LoadBinary(', 'static void AccumulateSpline(',
                                 'void NiBSplineData::CalculateSplineValue(float time, float* value, unsigned int dimension,\n'
                                 '                                         NiBSplineBasisData* basisData, unsigned int handle,',
                                 'void NiBSplineData::CalculateSplineValue(float time, float* value, unsigned int dimension,\n'
                                 '                                         NiBSplineBasisData* basisData, unsigned int handle)'),
    ANIM + 'niquattransform.cpp': ('NiQuaternion NiQuaternion::operator*(const NiQuaternion&',
                                    'void NiQuatTransform::ApplyTo(', 'void NiQuatTransform::SetTranslate(',
                                    'void NiQuatTransform::SetRotate(', 'void NiQuatTransform::SetScale(',
                                    'void NiQuatTransform::SetTranslateValid(', 'void NiQuatTransform::SetRotateValid(',
                                    'void NiQuatTransform::SetScaleValid(',
                                    'void NiQuatTransform::LoadBinary(', 'void NiQuatTransform::SaveBinary(',
                                    'void NiQuatTransform::GetViewerStrings('),
    ANIM + 'niquattransform.inl': ('bool NiQuatTransform::IsInvalid(',),
    ANIM + 'nibsplineinterpolator.cpp': (
        'NiBSplineInterpolator::NiBSplineInterpolator(', 'const NiRTTI* NiBSplineInterpolator::GetRTTI(',
        'void NiBSplineInterpolator::LoadBinary(', 'bool NiBSplineInterpolator::RegisterStreamables(',
        'void NiBSplineInterpolator::SaveBinary(', 'bool NiBSplineInterpolator::IsEqual(',
        'void NiBSplineInterpolator::GetViewerStrings(', 'void NiBSplineInterpolator::GetInterpolatorTimeRange(',
        'NiInterpolator* NiBSplineInterpolator::CloneForTimeRange(', 'bool NiBSplineInterpolator::IsCompressed(',
        'unsigned int NiBSplineInterpolator::vf56(', 'unsigned int NiBSplineInterpolator::vf61('),
    ANIM + 'nibsplinetransforminterpolator.cpp': (
        'void NiBSplineInterpolator::CopyMembers(', 'void NiBSplineTransformInterpolator::LoadBinary(',
        'unsigned short NiBSplineTransformInterpolator::GetChannelCount(',
        'bool NiBSplineTransformInterpolator::IsTransformValueSupported(',
        'unsigned int NiBSplineTransformInterpolator::GetDimension(',
        'unsigned int NiBSplineTransformInterpolator::GetDegree(',
        'unsigned int NiBSplineTransformInterpolator::GetChannelHandle(',
        'void NiBSplineTransformInterpolator::SetControlPointHandle(',
        'bool NiBSplineTransformInterpolator::GetChannelPosed(', 'NiObject* NiBSplineTransformInterpolator::MakeClone(',
        'NiObject* __cdecl NiBSplineTransformInterpolator::CreateObject(', 'bool NiBSplineTransformInterpolator::IsEqual(',
        'bool NiBSplineTransformInterpolator::UpdateTransform(', 'void NiBSplineTransformInterpolator::SaveBinary(',
        'void NiBSplineTransformInterpolator::GetViewerStrings('),
    ANIM + 'nibsplinecomptransforminterpolator.cpp': (
        'NiBSplineTransformInterpolator::NiBSplineTransformInterpolator(',
        'void NiBSplineTransformInterpolator::CopyMembers(', 'NiBSplineCompTransformInterpolator::NiBSplineCompTransformInterpolator()',
        'NiObject* __cdecl NiBSplineCompTransformInterpolator::CreateObject(',
        'const NiRTTI* NiBSplineCompTransformInterpolator::GetRTTI(',
        'NiObject* NiBSplineCompTransformInterpolator::MakeClone(', 'bool NiBSplineCompTransformInterpolator::IsEqual(',
        'void NiBSplineCompTransformInterpolator::LoadBinary(', 'void NiBSplineCompTransformInterpolator::SaveBinary(',
        'void NiBSplineCompTransformInterpolator::GetViewerStrings(', 'bool NiBSplineCompTransformInterpolator::IsCompressed(',
        'bool NiBSplineCompTransformInterpolator::UpdateTransform('),
    ANIM + 'nitransformdata.inl': ('NiQuaternion NiQuaternion::UnitInverse(',),
    ANIM + 'nifloatkey.cpp': ('int __cdecl RegisterFloatKeyOps(', *BLEND[ANIM + 'nifloatkey.cpp']),
    'src/gamebryo2.2/corelibs/niconsolerenderer/niconsoledirect3dtexture.cpp': (
        'bool __cdecl NiNoInterp::EqualColor(',),
    'src/staging/blk_00a20000_o2_decl_variant.cpp': ('float __cdecl NiNoInterp::Curvature(',),
    'src/generated/crt_callback_status_o2_variant.cpp': (
        'int __cdecl CrtCallbackStatus_UpdateState_00a28cb0(', 'int NiPosKey_RegisterLoader(',
        'int __cdecl Object_ComputeValue_00a2ce20(',
        'int __cdecl NiStepPosKey_DeleteArray_FillMemory_00a2a4d0(', 'int Object_ComputeValue_00a2d140(',
        'int NiBoolKey_RegisterLoader(', 'int CrtCallbackStatus_FillMemory_00a299f0('),
    ANIM + 'nicolorkey.cpp': ('NiColorA NiTrackSampling::Color(',),
    POSITION: (
        'NiColorA NiTrackSampling::ColorClamped(',
        'static NiQuaternion KeyQuaternion(', 'static void StoreKeyQuaternion(',
        'void __cdecl NiTrackSampling::FillBezierRotation(', 'void TCBRotationKey::CalculateDVals(',
        'void __cdecl NiTrackSampling::FillTCBRotation(',
        *(f'void __cdecl Ni{kind}Key_Interpolate(' for kind in (
            'LinRot', 'BezRot', 'TCBRot', 'StepRot', 'LinColor', 'StepColor', 'LinPos', 'StepPos')),
        'void __cdecl NiTrackSampling::InterpolateStepBool(', 'unsigned char __cdecl NiTrackSampling::SampleBoolDefault(',
        *(f'void NiTrackStream::{name}(' for name in (
            'ReadTime', 'WriteTime', 'ReadPosition', 'WritePosition', 'ReadFour', 'WriteRotation',
            'ReadTCBPosition', 'WriteTCBPosition', 'ReadTCBRotation', 'WriteTCBRotation', 'WriteColor')),
        *(f'void* __cdecl NiTrackSampling::Load{mode}Position(' for mode in ('Basic', 'Bezier', 'TCB')),
        *(f'void __cdecl NiTrackSampling::Save{kind}(' for kind in (
            'BasicPosition', 'BezierPosition', 'TCBPosition', 'BasicRotation',
            'BezierRotation', 'TCBRotation', 'StepBool', 'Color')),
        *(f'void __cdecl NiNoInterp::{name}(' for name in ('Position', 'Rotation', 'Boolean')),
        *(f'bool __cdecl NiNoInterp::Equal{name}(' for name in ('Float', 'Rotation', 'Bool')),
        *(f'bool __cdecl NiTrackSampling::Equal{name}(' for name in (
            'BezierPosition', 'TCBPosition', 'BezierRotation', 'TCBRotation')),
        'void __cdecl RegisterCurveOps(', 'void __cdecl Object_SetKeyFunctionTable(',
        'bool __cdecl Object_CompareHelpers_Thunk(', 'bool __cdecl Object_ForwardCall_00a2d680(',
        'bool __cdecl NiBoolKey_Equal_ForwardCall_00a2cc30(', 'bool __cdecl Object_AreDataEqual_Thunk(',
        'bool __cdecl Runtime_AreRecordsEqual_Thunk(',
        'NiQuaternion NiQuaternion::ScaleFourComponents(', 'inline float NiQuaternion::Dot(',
        'bool NiAnimationKey::FindKeyIndex(', 'NiQuaternion NiTrackSampling::Rotation(',
        'void NiTrackSampling::FillRotations(', 'void NiStepPosKey_DeleteArray(',
        'static bool InsertSimplePosition(', 'bool __cdecl NiTrackSampling::InsertLinearPosition(',
        'bool __cdecl NiTrackSampling::InsertStepPosition(',
        'void TCBPositionKey::NiTCBPosKey_CalculateDVals(', 'void __cdecl NiTrackSampling::FillTCBPosition(',
        'bool __cdecl NiTrackSampling::InsertTCBPosition(', 'void __cdecl NiTrackSampling::FillBezierPosition(',
        *(f'void* __cdecl NiTrackSampling::Allocate{name}(' for name in (
            'BasicPosition', 'BezierPosition', 'TCBPosition', 'LinearColor', 'StepColor', 'StepBool')),
        *(f'void __cdecl NiTrackSampling::Copy{name}(' for name in (
            'BasicPosition', 'BezierPosition', 'TCBPosition', 'FourComponentKey',
            'BezierRotation', 'TCBRotation', 'StepBool'))),
    ROTATION: ('static bool InsertSimpleRotation(', 'bool __cdecl NiTrackSampling::InsertLinearRotation(',
               'bool __cdecl NiTrackSampling::InsertStepRotation(',
               'bool __cdecl NiTrackSampling::InsertStepBool(',
               'static bool InsertColor(', 'bool __cdecl NiTrackSampling::InsertLinearColor(',
               'bool __cdecl NiTrackSampling::InsertStepColor(',
               'void* __cdecl NiTrackSampling::AllocateBasicRotation(',
               'void* __cdecl NiTrackSampling::AllocateBezierRotation(',
               *(f'void* __cdecl NiTrackSampling::Load{kind}(' for kind in (
                   'BasicRotation', 'BezierRotation', 'TCBRotation', 'StepColor'))),
    'src/staging/blk_00a20000_o2_ehsc_noehsc_variant.cpp': (
        'void* __cdecl NiTrackSampling::AllocateTCBRotation(', 'void* __cdecl NiTrackSampling::LoadLinearColor('),
    'src/gamebryo2.2/corelibs/niconsolerenderer/niconsolepersistentsrctexturerendererdata.cpp': (
        'void* __cdecl NiTrackSampling::LoadStepBool(',),
    ANIM + 'niboolkey.cpp': ('void NiTrackStream::WriteBool(', 'unsigned char __cdecl NiTrackSampling::SampleBool('),
    'src/gamebryo2.2/corelibs/nisystem/nibinaryloadsave.h': ('void NiTrackStream::ReadBool(',),
    ANIM + 'niposkey.cpp': ('NiPoint3 PositionKeyInterpolator::InterpolatePosition(',
                             'NiPoint3 NiTrackSampling::Position(', 'bool __cdecl NiNoInterp::EqualPosition('),
    ANIM + 'nirotkey.cpp': ('NiQuaternion __cdecl TimedRotationKey::InterpolatePosition(',),
    ANIM + 'nianimationkey.cpp': ('void NiAnimationKey::GuaranteeKeyAtStartAndEnd(', 'void NiAnimationKey::CopySequence('),
    ANIM + 'nieulerrotkey.cpp': ('void FnvKeys::EulerKey::SetChannelValues(',),
    'src/staging/blk_00a60000_o2.cpp': ('NiQuaternion NiQuaternion::Negate()',),
    ANIM + 'bsrotaccumtransfinterpolator.cpp': ('static NiQuaternion AccumulateRotation(',),
    'src/fallout_shared/bgsdecalmanager.cpp': ('void NiMatrix3::SetCol(unsigned int uiIndex, float ',),
    'src/gamebryo2.2/corelibs/nimain/niquaternion_od_variant.cpp': (
        'void NiQuaternion::ToRotationMatrix(NiMatrix3&',),
    ANIM + 'niblendaccumtransforminterpolator.cpp': (
        'bool NiQuatTransform::operator==(',
        'static NiQuaternion TransformRotation(', 'static void SetRotation(',
        'static void SetReferenceRotation('),
    DATA: ('void NiTransformData::SetPositionKeyStorage(', 'void NiTransformData::SetScaleKeyStorage(',
           'void NiTransformData::ReplaceRotAnim(', 'void NiTransformData::ReplacePosAnim(',
           'void NiTransformData::ReplaceScaleAnim(', 'NiTransformData::~NiTransformData(',
           'NiObject* __cdecl NiTransformData::CreateObject(', 'const NiRTTI* NiTransformData::GetRTTI(',
           'void NiTransformData::GetViewerStrings(', 'bool NiTransformData::IsEqual(',
           'void NiTransformData::LoadBinary(', 'void NiTransformData::SaveBinary(',
           'void NiTransformData::GuaranteeKeysAtStartAndEnd(', 'void NiTransformData::GetSequenceData(',
           'void FnvKeys::EulerKey::ClearFloatKeys(',
           'NiBlendInterpolator* NiFloatsExtraDataPoint3Controller::GetBlendInterpolator(',
           'bool NiFloatsExtraDataPoint3Controller::ControlsTransform('),
    'src/staging/blk_00580000_od.cpp': (
        'TimedRotationKey* NiTransformData::GetRotAnim(',
        'TimedRotationKey* NiTransformInterpolator::GetRotData('),
    INTERP: (
        'static inline bool TransformIsValid(', 'static inline void CopyTransformRotation(',
        'static inline void SetTransformPosition(', 'bool NiTransformInterpolator::UpdateTransform(',
        'NiInterpolator* NiTransformInterpolator::CloneForTimeRange(',
        'void NiTransformInterpolator::SetActiveTimeRange(',
        'NiObject* __cdecl NiTransformInterpolator::CreateObject(',
        'const NiRTTI* NiTransformInterpolator::GetRTTI(',
        'bool NiTransformInterpolator::IsTransformValueSupported(',
        'NiObject* NiTransformInterpolator::MakeClone(',
        'void NiTransformInterpolator::CopyMembers(',
        'void NiTransformInterpolator::LoadBinary(',
        'void NiTransformInterpolator::LinkObject(',
        'bool NiTransformInterpolator::RegisterStreamables(',
        'void NiTransformInterpolator::SaveBinary(',
        'bool NiTransformInterpolator::IsEqual(',
        'void NiTransformInterpolator::GetViewerStrings(',
        'NiTransformInterpolator::NiTransformInterpolator(NiTransformData*',
        'NiTransformInterpolator::NiTransformInterpolator(NiQuatTransform ',
        'PositionKeyInterpolator* NiTransformInterpolator::GetPosData(',
        'TimedAnimationKey* NiTransformInterpolator::GetScaleData(',
        'unsigned short NiTransformInterpolator::GetKeyChannelCount(',
        'NiAnimationKey::KeyContent NiTransformInterpolator::GetKeyContent(',
        'NiAnimationKey::KeyType NiTransformInterpolator::GetKeyType(',
        'bool NiTransformInterpolator::GetChannelPosed(',
        'unsigned int NiTransformInterpolator::GetColorKeyCount(',
        'unsigned char NiTransformInterpolator::GetColorKeySize(',
        'NiAnimationKey* NiTransformInterpolator::GetChannelKeys(',
        'void NiTransformInterpolator::SetTransformData('),
})


def bodies():
    tread = ANIM + 'bsmultitargettreadtransfcontroller.cpp'
    # Include the native table declarations, not test aliases for PC addresses.
    declarations = [
        bool_data_bodies(),
        # Exercise the controller's own implementation. The same TU also holds
        # a module initializer and an unrelated NiControllerSequence operation.
        section(tread, 'NiInterpolator* BSMultiTargetTreadTransfController::GetInterpolator('),
        section(tread, 'const NiRTTI* BSMultiTargetTreadTransfController::GetRTTI(',
                'unsigned short BSMultiTargetTreadTransfController::AddInterpolatorTarget('),
        section(tread, 'void BSMultiTargetTreadTransfController::LoadBinary(',
                'void BSMultiTargetTreadTransfController::Update('),
        section('src/fallout_shared/animation.cpp', 'NiObject* __cdecl NiObject_DynamicCast('),
        section('src/bscore/bssimplearray.h', 'NiAVObject* NiNode::GetAt('),
        section('src/staging/blk_004e0000_od.cpp', 'template <class Controller>\nstatic void RemoveControlledSubtree('),
        selected_bodies(ROOT, {
            'src/staging/blk_00420000_od.cpp': (
                'void NiAVObject::SetSelectiveUpdateTransformsOverride(',
                'void NiMultiTargetTransformController::SetInterpolatorTarget(',
                'unsigned short NiMultiTargetTransformController::FindTarget('),
            'src/staging/blk_004e0000_od.cpp': (
                'void NiMultiTargetTransformController::RemoveNodeRecurse(',
                'void BSMultiTargetTreadTransfController::RemoveNodeRecurse('),
            'src/staging/blk_00a20000_o2.cpp': ('NiObject* __cdecl BSMultiTargetTreadTransfController::CreateObject(',),
            ANIM + 'nitransformcontroller_o2_variant.cpp': (
                'BSMultiTargetTreadTransfController::BSMultiTargetTreadTransfController(unsigned short',),
            SINGLE: (
                'unsigned short BSMultiTargetTreadTransfController::GetTargetCount(',
                'void BSMultiTargetTreadTransfController::SaveBinary(',
                'bool BSMultiTargetTreadTransfController::RegisterStreamables(',
                'bool BSMultiTargetTreadTransfController::IsEqual('),
            'src/fallout_shared/modelloader.cpp': ('void NiNode::RemoveControlledTargets(',),
        }),
        section(MAIN + 'nitimecontroller.h', 'inline NiTimeController* NiTimeController::GetNext()',
                'inline unsigned int NiStream::GetFileVersion() const', end=' }'),
        section(MAIN + 'nitimecontroller.h', 'template <class T> void NiBinaryStreamLoad(',
                'template <class T> void ReadBinaryValue('),
        section(TIME, 'static const float kNegInfinity =', end=';'),
        section(TIME, 'NiTimeController::NiTimeController()', end='{}'),
        section(TIME, 'NiTimeController::~NiTimeController()', end=';'),
        section(TIME, 'template <class T> inline void BinarySave_a6d730(', 'template <class T> inline void Save_a6d730('),
        section(MAIN + 'nitimecontroller.h', 'inline void NiTimeController::SetForceUpdate(',
                'inline bool GetControllerComputeScaledTime(', end='}'),
        section(BASE, 'const float NiInterpController::INVALID_TIME', end=';'),
        section(BASE, 'NiInterpController::NiInterpController() throw()'),
        section(BASE, 'NiInterpController::~NiInterpController()', end=';'),
        section(CTRL, 'NiTransformController::NiTransformController()', end=';'),
        section(CTRL, 'NiTransformController::~NiTransformController()', end=';'),
        section('src/bsshader/imagespacemanager.cpp', 'inline NiUpdateData::NiUpdateData(float time)', end='{}'),
        section(ANIM + 'nitransformcontroller_o2_variant.cpp', 'void NiSingleInterpController::CopyMemberData('),
        section('src/gamebryo2.2/corelibs/niparticle/nipsysresetonloopctlr.cpp', 'bool NiInterpController::RegisterStreamables(',
                'void NiInterpController::SaveBinary('),
        section('src/gamebryo2.2/corelibs/niparticle/nipsysresetonloopctlr.cpp', 'bool NiInterpController::IsEqual('),
        section(ANIM + 'niinterpcontroller.cpp', 'void NiInterpController::GetViewerStrings('),
        section(ANIM + 'nisingleinterpcontroller.cpp', 'void NiSingleInterpController::LoadBinary('),
        section(ANIM + 'nisingleinterpcontroller.cpp', 'void NiSingleInterpController::SetInterpolator('),
        section(ANIM + 'nimaterialcolorcontroller.cpp', 'inline unsigned int NiStream::version()', end=' }'),
        # NiPoint3InterpController::vf59 has no provider. Keep both production bodies intact;
        # only rebind the receiver to the fixture's shared NiSingleInterpController prefix.
        *(section(ANIM + 'ni' + kind.lower() + 'colorcontroller.cpp', f'void Ni{kind}ColorController::LinkObject(')
          .replace(f'void Ni{kind}ColorController::', f'void Point{kind}Link::', 1)
          for kind in ('Light', 'Material')),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiColorData::ms_RTTI(', end=';'),
        section(ANIM + 'niquattransform.inl', 'NiQuatTransform::NiQuatTransform()', end='{}'),
        section(INTERP, 'NiTransformInterpolator::~NiTransformInterpolator()', end=';'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiTransformInterpolator::ms_RTTI(', end=';'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiBSplineData::ms_RTTI(', end=';'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiBSplineBasisData::ms_RTTI(', end=';'),
        section(ANIM + 'nibsplinebasisdata.cpp', 'NiBSplineBasisData::~NiBSplineBasisData()', end=';'),
        section(ANIM + 'nibsplineinterpolator.cpp', 'NiBSplineInterpolator::~NiBSplineInterpolator()', end=';'),
        section(ANIM + 'niquattransform.cpp', 'static constexpr float kInvalidTransformValue', end=';'),
        *(section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI ' + name + '::ms_RTTI(', end=';')
          for name in ('NiBSplineInterpolator', 'NiBSplineTransformInterpolator', 'NiBSplineCompTransformInterpolator',
                       'NiBSplineFloatInterpolator', 'NiBSplineCompFloatInterpolator',
                       'NiBSplinePoint3Interpolator', 'NiBSplineCompPoint3Interpolator',
                       'NiBSplineColorInterpolator', 'NiBSplineCompColorInterpolator')),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiColorInterpolator::ms_RTTI(', end=';'),
        section('src/fallout_shared/tesimagespacemodifier.cpp', 'NiColorInterpolator::~NiColorInterpolator()', end=';'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiPosData::ms_RTTI(', end=';'),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiPoint3Interpolator::ms_RTTI(', end=';'),
        section(ANIM + 'nipoint3interpolator.cpp', 'NiPoint3Interpolator::~NiPoint3Interpolator()', end=';'),
        section(ANIM + 'niinterpolator.cpp', 'constexpr NiPoint3 NiInterpolator::INVALID_POINT3', end=';'),
        section(ANIM + 'niinterpolator.cpp', 'constexpr NiColorA NiInterpolator::INVALID_COLOR', end=';'),
        section(ANIM + 'nigeommorphercontroller.cpp', 'inline void NiInterpolator::IncRefCount(',
                'inline void NiInterpolator::DecRefCount('),
        section(ANIM + 'niinterpolator.cpp', 'const float NiInterpolator::INVALID_FLOAT', end=';'),
        section(BLEND_BASE, 'const NiRTTI NiBlendInterpolator::ms_RTTI(', end=';'),
        section(BLEND_FLOAT, 'const NiRTTI NiBlendFloatInterpolator::ms_RTTI(', end=';'),
        section(BLEND_COLOR, 'const NiRTTI NiBlendColorInterpolator::ms_RTTI(', end=';'),
        section(BLEND_COLOR, 'NiBlendColorInterpolator::~NiBlendColorInterpolator()', end=';'),
        section(BLEND_POINT3, 'const NiRTTI NiBlendPoint3Interpolator::ms_RTTI(', end=';'),
        section(BLEND_POINT3, 'NiBlendPoint3Interpolator::NiBlendPoint3Interpolator(', end='{}'),
        section(BLEND_POINT3, 'NiBlendPoint3Interpolator::~NiBlendPoint3Interpolator()', end=';'),
        section(MAIN + 'console/nimatrix3.cpp', '__forceinline NiPoint3::NiPoint3(float', end='{}'),
        section(MAIN + 'console/nimatrix3.cpp', 'inline bool NiPoint3::operator==(const NiPoint3& other) const'),
        section(BLEND_BASE, 'const float NiBlendInterpolator::INVALID_TIME', end=';'),
        blend_viewer_bodies(),
        section(ANIM + 'niblendinterpolator_noehsc_variant.cpp', 'unsigned char NiBlendInterpolator::ms_ucArrayGrowBy',
                end=';'),
        section(BLEND_BASE, 'NiBlendInterpolator__InterpArrayItem& NiBlendInterpolator__InterpArrayItem::operator=('),
        section(BLEND_BASE, 'unsigned char NiBlendInterpolator::AddInterpolatorItem('),
        section(BLEND_BASE, 'void NiBlendInterpolator::RemoveInterpolatorAt('),
        section(ANIM + 'nifloatinterpolator.cpp', 'const NiRTTI NiFloatInterpolator::ms_RTTI(', end=';'),
        section(POSITION, 'inline NiFloatInterpolator::NiFloatInterpolator()', end='{}'),
        section(ANIM + 'nifloatinterpolator.cpp', 'NiFloatInterpolator::NiFloatInterpolator(NiFloatData*', end='{}'),
        section(ANIM + 'nifloatinterpolator.cpp', 'NiFloatInterpolator::NiFloatInterpolator(float', end='{}'),
        section('src/fallout_shared/tesimagespacemodifier.cpp', 'NiFloatInterpolator::~NiFloatInterpolator()', end=';'),
        section('src/staging/blk_00a40000_o2.cpp', 'static void ReplaceLookAtChild('),
        *(section('src/staging/blk_00a40000_o2.cpp', f'void NiLookAtInterpolator::Set{kind}Interpolator(')
          .replace('void NiLookAtInterpolator::', 'void LegacyLookSlots::', 1)
          for kind in ('Translate', 'Roll', 'Scale')),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiTransformData::ms_RTTI(', end=';'),
        section(ANIM + 'niblendquaternioninterpolator.cpp', 'inline NiQuaternion::NiQuaternion()', end='{}'),
        section(QUAT, 'constexpr NiQuaternion NiQuaternion::IDENTITY(', end=';'),
        section(QUAT, 'static const float g_fSnapEpsilonA6E', end=';'),
        section(QUAT, 'static constexpr float kQuaternionPi', end=';'),
        section(ANIM + 'niposkey_decls.h', 'typedef void(__cdecl* NiPosInterpFunction)',
                'static constexpr FnvKeys::View<NiPosInterpFunction>', end=';'),
        section(ANIM + 'nirotkey_decls.h', 'typedef void(__cdecl* NiRotKeyInterpFn)',
                'static constexpr FnvKeys::View<NiRotKeyInterpFn>', end=';'),
        section(ANIM + 'nirotkey.cpp', '#define KEY_TIME(', '#define KEY_AT(', end='\n\n'),
    ]
    for name, unit in (('NiInterpolator', 'niinterpolator'), ('NiKeyBasedInterpolator', 'nikeybasedinterpolator_o2_variant')):
        path = ANIM + unit + '.cpp'
        declarations.append(section(path, 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
        declarations.append(section(path, name + '::~' + name + '()', end=';'))
    morph = ANIM + 'nigeommorphercontroller.cpp'
    declarations.extend((
        section(MAIN + 'nitimecontroller.h', 'inline NiTimeController* NiObjectNET::GetControllers()', end=' }'),
        section('src/gamebryo2.2/corelibs/nisystem/console/nisystem.cpp', 'int NiStricmp('),
        section(SINGLE, 'const unsigned short NiInterpController::INVALID_INDEX', end=';'),
        section(MAIN + 'nifixedstring.inl', 'NiFixedString& NiFixedString::operator=(const char*'),
        section(TIME, 'void NiTimeController::ProcessClone('),
        section(TIME, 'void NiTimeController::SetTarget('),
        section(ANIM + 'bsblendtreadtransfinterpolator.cpp', 'NiBlendInterpolator::NiBlendInterpolator()', end='{}'),
        section('src/staging/blk_00a40000_o2.cpp', 'BSBlendTreadTransfInterpolator::BSBlendTreadTransfInterpolator()', end='{}'),
        section('src/staging/blk_00a40000_o2.cpp', 'BSBlendTreadTransfInterpolator::~BSBlendTreadTransfInterpolator()', end=';'),
        section('src/staging/blk_00a40000_o2.cpp', 'NiObject* __cdecl BSBlendTreadTransfInterpolator::CreateObject('),
        section(ANIM + 'bsblendtreadtransfinterpolator.cpp', 'const NiRTTI BSBlendTreadTransfInterpolator::ms_RTTI(', end=';'),
        selected_bodies(ROOT, {ANIM + 'bsblendtreadtransfinterpolator.cpp': (
            'const NiRTTI* BSBlendTreadTransfInterpolator::GetRTTI(',
            'NiObject* BSBlendTreadTransfInterpolator::MakeClone(',
            'bool BSBlendTreadTransfInterpolator::InterpolatorIsCorrectType(',
            'void BSBlendTreadTransfInterpolator::LoadBinary(',
            'void BSBlendTreadTransfInterpolator::SaveBinary(',
            'bool BSBlendTreadTransfInterpolator::RegisterStreamables(',
            'bool BSBlendTreadTransfInterpolator::IsEqual(',
            'bool BSBlendTreadTransfInterpolator::UpdateSingleInterpolator(',
            'bool BSBlendTreadTransfInterpolator::UpdateAccumulatedTransform(',
            'bool BSBlendTreadTransfInterpolator::UpdateTransform(')}),
        section('src/staging/blk_00a40000_o2.cpp', 'NiBlendTransformInterpolator::NiBlendTransformInterpolator()', end='{}'),
        section(ANIM + 'niblendtransforminterpolator.cpp', 'const NiRTTI NiBlendTransformInterpolator::ms_RTTI(', end=';'),
        section(ANIM + 'niblendtransforminterpolator.cpp', 'NiBlendTransformInterpolator::NiBlendTransformInterpolator(bool', end='{}'),
        section(ANIM + 'niblendtransforminterpolator.cpp', 'NiBlendTransformInterpolator::~NiBlendTransformInterpolator()', end='{}'),
        selected_bodies(ROOT, {
            ANIM + 'niblendtransforminterpolator.cpp': (
                'const NiRTTI* NiBlendTransformInterpolator::GetRTTI(',
                'NiObject* NiBlendTransformInterpolator::MakeClone(',
                'void NiBlendTransformInterpolator::LoadBinary(',
                'bool NiBlendTransformInterpolator::UpdateTransform(',
                'bool NiBlendTransformInterpolator::BlendValues(',
                'bool NiBlendTransformInterpolator::IsEqual(',
                'bool NiBlendTransformInterpolator::InterpolatorIsCorrectType(',
                'void NiBlendTransformInterpolator::CreateCloneInPlace('),
            ANIM + 'niblendtransforminterpolator_decl_variant.cpp': (
                'bool NiBlendTransformInterpolator::StoreSingleValue(',),
        }),
        section('src/staging/blk_00a60000_o2.cpp', 'void __cdecl AddScaledPoints('),
        section(POSITION, 'bool __fastcall NiParallelUpdateTaskManager_AddTask('),
        section(ANIM + 'nifloatinterpolator.inl', 'void NiFloatInterpolator::SetAnimationKeys('),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiMorphData::ms_RTTI(', end=';'),
        section('src/staging/blk_00a40000_o2.cpp', 'NiObject* __cdecl NiMorphData::CreateObject('),
        section(morph, 'bool DAT_011f3724 =', 'unsigned char DAT_011f3725 =', end=';'),
        section(ANIM + 'nikeyframemanager.cpp', 'unsigned int NiGeomMorpherController::GetNumTargets('),
        section(ANIM + 'nigeommorphercontroller.inl', 'void NiGeomMorpherController::AllocateInterpArray('),
        section(ANIM + 'nigeommorphercontroller_noehsc_variant.cpp', 'void NiGeomMorpherController::LoadBinary('),
        section(ANIM + 'nigeommorphercontroller_od_variant_o2_nood_variant.cpp',
                'void NiGeomMorpherController::GetViewerStrings('),
        selected_bodies(ROOT, {morph: (
            'unsigned short NiGeomMorpherController::GetTargetIndex(const char*',
            'unsigned short NiGeomMorpherController::GetTargetIndex(const NiFixedString&',
            'void NiGeomMorpherController::CopyMemberData(',
            'const char* NiGeomMorpherController::GetTargetName(',
            'NiInterpolator* NiGeomMorpherController::GetInterpolator(',
            'void NiGeomMorpherController::SetInterpolator(',
            'NiBlendInterpolator* NiGeomMorpherController::GetBlendInterpolator(',
            'bool NiGeomMorpherController::ControlsTransform(',
            'NiInterpolator* NiGeomMorpherController::GetInterpolatorAtIndex(',
            'void NiGeomMorpherController::OnPreDisplay(',
            'unsigned short NiGeomMorpherController::GetTargetCount(',
            'void NiGeomMorpherController::SetInterpolatorForTarget(',
            'const NiRTTI* NiGeomMorpherController::GetRTTI(',
            'bool NiGeomMorpherController::TargetIsRequiredType(',
            'NiPoint3* NiGeomMorpherController::GetVertexData(',
            'void NiGeomMorpherController::UpdateMorphWeights(',
            'void NiGeomMorpherController::LinkObject(',
            'void NiGeomMorpherController::SetTarget(',
            'void NiGeomMorpherController::SetActiveTimeRange(',
            'bool NiGeomMorpherController::RegisterStreamables(',
            'void NiGeomMorpherController::AdvanceControllerTime(',
            'void NiGeomMorpherController::CalculateMorphBound(',
            'void NiGeomMorpherController::ProcessClone(',
            'void* NiGeomMorpherController::InterpItem::operator new[](',
            'void NiGeomMorpherController::InterpItem::operator delete[](',
            'inline NiGeomMorpherController::InterpItem::~InterpItem(',
            'void NiGeomMorpherController::SetMorphData(',
            'void NiGeomMorpherController::Update(',
            'NiObject* __cdecl NiGeomMorpherController::CreateObject(',
            'bool NiGeomMorpherController::IsEqual(',
            'const NiFixedString& NiMorphData::MorphTarget::GetName(',
            'NiObject* NiGeomMorpherController::MakeClone(',
            'void NiGeomMorpherController::SaveBinary(',
            'NiGeomMorpherController::InterpItem::InterpItem(',
            'NiGeomMorpherController::~NiGeomMorpherController(',
        )}),
    ))
    methods = selected_bodies(ROOT, PARTS)
    return '\n'.join((*declarations, methods, '#undef KEY_TIME\n#undef KEY_AT',
                      section(INTERP, 'namespace fnv_00a3fb20 {', 'void NiTransformInterpolator::GetInterpolatorTimeRange('),
                      section(INTERP, 'struct S00a3ffd0_PosKey', 'void NiTransformInterpolator::Collapse(')))


def run(headers, optimize=False, ni_libs=None):
    support = ROOT / 'tools/x64'
    libs = [(ni_libs or BUILD).resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(lib.is_file() for lib in libs):
        raise SystemExit('Run tools/build_niobject.py first')
    with TemporaryDirectory(prefix='fnv-transform-keys-') as folder:
        out = Path(folder)
        # Keep vcvars, compiler and linker scratch beside this isolated build.
        os.environ.update(TEMP=folder, TMP=folder)
        cl, env = find_msvc('x86')
        env.update(TEMP=folder, TMP=folder)
        if headers is None:
            headers = out / 'sources'
            prepare_selected_tree(ROOT, headers, [DATA, INTERP, BLEND_BASE, CTRL, TIME,
                                                  ANIM + 'nimorphdata.cpp', ANIM + 'nimorphdata_noehsc_variant.cpp',
                                                  ANIM + 'bsmultitargettreadtransfcontroller.cpp',
                                                  ANIM + 'bsmultitargettreadtransfcontroller_ehsc_noehsc_variant.cpp',
                                                  ANIM + 'bsblendtreadtransfinterpolator.cpp',
                                                  ANIM + 'nimultitargettransformcontroller.cpp',
                                                  ANIM + 'nimultitargettransformcontroller_noehsc_variant.cpp',
                                                  ANIM + 'nibsplinecomptransforminterpolator.cpp'], 'x86')
        inc = headers.resolve() / 'include'
        for name in ('fnv_x64.h', 'fnv_float_track.h', 'NiTransformController.h',
                     'NiTransformKeys.h', 'NiTransformData.h', 'NiTransformInterpolator.h',
                     'NiQuaternion.h', 'NiMatrix3.h', 'NiTrackSampling.h', 'NiTrackStorage.h', 'NiTrackRecords.h',
                     'NiNoInterpKeys.h', 'NiPayloadCallbacks.h', 'NiTrackStream.h',
                     'NiPositionCallbacks.h', 'NiPosData.h', 'NiPoint3Interpolator.h'):
            if not (inc / name).is_file():
                raise FileNotFoundError(inc / name)
        stream_header = (inc / 'NiTrackStream.h').read_text(encoding='latin1')
        if stream_header.count('static_assert(sizeof(T)') != 2:
            raise ValueError('Generated key stream header lost its scalar width checks')
        (out / 'transform_bodies.inl').write_text(bodies(), encoding='latin1')
        exe = out / 'transform-keys.exe'
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/O2' if optimize else '/Od',
            '/Zc:sizedDealloc-', '/FIintrin.h',
            '/FI' + str(inc / 'fnv_x64.h'), '/DFNV_TEST_COMPILED_NIOBJECT',
            '/I' + str(inc), '/I' + str(headers.resolve() / ANIM), '/I' + folder, str(support / 'transform_keys_smoke.cpp'),
            str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
            *(str(headers.resolve() / ANIM / file)
              for file in ('nimorphdata.cpp', 'nimorphdata_noehsc_variant.cpp',
                           'bsmultitargettreadtransfcontroller_ehsc_noehsc_variant.cpp',
                           'nimultitargettransformcontroller.cpp', 'nimultitargettransformcontroller_noehsc_variant.cpp')),
            *(str(support / (name + '.cpp')) for name in (
                'fnv_native_scene_stream', 'fnv_native_packed_collision',
                'fnv_native_nistream', 'fnv_native_nistream_load', 'fnv_native_nistream_strings',
                'fnv_native_extradata', 'fnv_native_global_new')),
            *map(str, libs), '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
            'user32.lib', 'advapi32.lib',
        ], cwd=folder, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Not a native Win32 image')
        try:
            subprocess.run([exe], cwd=folder, env=env, check=True, timeout=15)
        finally:
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES', help='Existing Win32 generated source tree')
    parser.add_argument('--optimize', action='store_true', help='Compile with /O2 instead of /Od')
    parser.add_argument('--ni-libs', type=Path, default=BUILD, help='Precompiled Win32 scene provider libraries')
    args = parser.parse_args()
    run(args.reuse_headers, args.optimize, args.ni_libs)
