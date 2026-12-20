#!/usr/bin/env python3
"""Check Win32 controller RTTI and viewer output against the production scene providers."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_blend_stream import PARTS as BLEND, blend_viewer_bodies
from test_pass_pool import section
from test_uv_controller import ANIM, MAIN
from x64_sources import prepare_selected_tree


TIME = MAIN + 'nitimecontroller.cpp'
DESCRIPTORS = 'src/generated/global_object_initializers_o2.cpp'
TYPES = ('NiLookAtController', 'NiPathController', 'NiUVController', 'NiFloatController', 'NiRollController')


def unit(name):
    return ANIM + name.lower() + '.cpp'


def production_methods():
    definitions = [section(DESCRIPTORS, 'const NiRTTI ' + name + '::ms_RTTI(', end=';')
                   for name in TYPES]
    interp = unit('NiInterpController')
    single = unit('NiSingleInterpController')
    multi = unit('NiMultiTargetTransformController')
    base = unit('NiInterpolator')
    keyed = ANIM + 'nikeybasedinterpolator_o2_variant.cpp'
    definitions.extend((
        section(TIME, 'template <class T> inline void BinarySave_a6d730(',
                'template <class T> inline void Save_a6d730('),
        section(MAIN + 'nitimecontroller.h', 'inline NiTimeController* NiTimeController::GetNext()', end='}'),
        section(MAIN + 'nitimecontroller.h', 'inline void NiTimeController::SetForceUpdate(',
                'inline bool GetControllerComputeScaledTime(', end='}'),
        section(TIME, 'namespace ScaledTimeMath {', 'float NiTimeController::ComputeScaledTime('),
        section(interp, 'const float NiInterpController::INVALID_TIME', end=';'),
        section(multi, 'NiMultiTargetTransformController::NiMultiTargetTransformController()', end='{}'),
        section(multi, 'NiMultiTargetTransformController::NiMultiTargetTransformController(unsigned short'),
        section(multi, 'NiMultiTargetTransformController::~NiMultiTargetTransformController()'),
        section(single, 'const unsigned short NiInterpController::INVALID_INDEX', end=';'),
        section(single, 'void NiSingleInterpController::SetInterpolator('),
        section(ANIM + 'nigeommorphercontroller.cpp', 'inline void NiInterpolator::IncRefCount(',
                'inline void NiInterpolator::DecRefCount('),
        section(base, 'const float NiInterpolator::INVALID_FLOAT', end=';'),
        section(unit('NiBlendInterpolator'), 'const float NiBlendInterpolator::INVALID_TIME', end=';'),
        section(ANIM + 'niblendinterpolator_noehsc_variant.cpp', 'unsigned char NiBlendInterpolator::ms_ucArrayGrowBy',
                end=';'),
        blend_viewer_bodies(),
        section('src/staging/blk_00a40000_o2.cpp', 'NiBlendTransformInterpolator::NiBlendTransformInterpolator()', end='{}'),
        section(unit('NiBlendTransformInterpolator'), 'NiBlendTransformInterpolator::NiBlendTransformInterpolator(bool', end='{}'),
        section(unit('NiBlendTransformInterpolator'), 'NiBlendTransformInterpolator::~NiBlendTransformInterpolator()', end='{}'),
        section(ANIM + 'niquattransform.inl', 'NiQuatTransform::NiQuatTransform()', end='{}'),
        section('src/bsshader/imagespacemanager.cpp', 'inline NiUpdateData::NiUpdateData(float time)', end='{}'),
        section(unit('NiQuatTransform'), 'static constexpr float kInvalidTransformValue', end=';'),
        section(unit('NiBlendQuaternionInterpolator'), 'inline NiQuaternion::NiQuaternion()', end='{}'),
        section('src/staging/blk_00a20000_o2.cpp', 'inline NiFloatInterpolator::NiFloatInterpolator()', end='{}'),
        section(unit('NiFloatInterpolator'), 'NiFloatInterpolator::NiFloatInterpolator(NiFloatData*', end='{}'),
        section(unit('NiFloatInterpolator'), 'NiFloatInterpolator::NiFloatInterpolator(float', end='{}'),
        section('src/fallout_shared/tesimagespacemodifier.cpp', 'NiFloatInterpolator::~NiFloatInterpolator()', end=';'),
    ))
    for name, path in (('NiInterpolator', base), ('NiKeyBasedInterpolator', keyed)):
        definitions.append(section(path, 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
        definitions.append(section(path, name + '::~' + name + '()', end=';'))
    for name in ('NiFloatInterpolator', 'NiBlendInterpolator', 'NiBlendTransformInterpolator'):
        definitions.append(section(unit(name), 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
    parts = {
        TIME: ['char* __cdecl BuildAppTimeOrInitString(const char* pcPrefix',
               'char* __cdecl NiTimeController_GetViewerString(const char* pcPrefix',
               'bool NiTimeController::RegisterStreamables(', 'void NiTimeController::SaveBinary(',
               'bool NiTimeController::IsEqual(', 'void NiTimeController::ProcessClone(',
               'void NiTimeController::GetViewerStrings(', 'bool NiTimeController::DontDoUpdate('],
        unit('NiLightDimmerController'): ['inline bool GetManagerControlled(', 'void __fastcall UpdateDimmer('],
        interp: ['void NiInterpController::AdvanceControllerTime(', 'void NiInterpController::GetViewerStrings('],
        'src/gamebryo2.2/corelibs/niparticle/nipsysresetonloopctlr.cpp': [
            'bool NiInterpController::RegisterStreamables(', 'void NiInterpController::SaveBinary(',
            'bool NiInterpController::IsEqual('],
        single: ['const NiRTTI* NiInterpController::GetRTTI(', 'const NiRTTI* NiSingleInterpController::GetRTTI(',
                 'unsigned short NiSingleInterpController::GetTargetCount(',
                 'const char* NiSingleInterpController::GetTargetName(',
                 'unsigned short NiSingleInterpController::GetTargetIndex(const char*',
                 'NiInterpolator* NiSingleInterpController::GetInterpolator(',
                 'void NiSingleInterpController::SetActiveTimeRange(',
                 'unsigned short NiSingleInterpController::GetTargetIndex(const NiFixedString&',
                 'void NiSingleInterpController::AdvanceControllerTime(',
                 'bool NiSingleInterpController::RegisterStreamables(', 'void NiSingleInterpController::SaveBinary(',
                 'bool NiSingleInterpController::IsEqual(', 'void NiSingleInterpController::GetViewerStrings('],
        multi: ['const NiRTTI* NiMultiTargetTransformController::GetRTTI(',
                'void NiMultiTargetTransformController::Update(',
                'unsigned short NiMultiTargetTransformController::GetTargetCount(',
                'const char* NiMultiTargetTransformController::GetTargetName(',
                'unsigned short NiMultiTargetTransformController::GetTargetIndex(const char*',
                'unsigned short NiMultiTargetTransformController::GetTargetIndex(const NiFixedString&',
                'NiInterpolator* NiMultiTargetTransformController::GetInterpolator(',
                'NiBlendInterpolator* NiMultiTargetTransformController::GetBlendInterpolator(',
                'void NiMultiTargetTransformController::SetActiveTimeRange(',
                'void NiMultiTargetTransformController::AdvanceControllerTime(',
                'void NiMultiTargetTransformController::CopyMemberData(',
                'void NiMultiTargetTransformController::ProcessClone(',
                'void NiMultiTargetTransformController::SaveBinary(',
                'bool NiMultiTargetTransformController::IsEqual(',
                'void NiMultiTargetTransformController::GetViewerStrings('],
        ANIM + 'nimultitargettransformcontroller_noehsc_variant.cpp': [
            'void NiMultiTargetTransformController::AllocateStorage(',
            'void NiMultiTargetTransformController::ClearInterpolators('],
        ANIM + 'niblendinterpolator_ehsc_noehsc_variant.cpp': ['NiBlendInterpolator::NiBlendInterpolator('],
        unit('NiBlendInterpolator'): ['NiBlendInterpolator::~NiBlendInterpolator()',
                                      'const NiRTTI* NiBlendInterpolator::GetRTTI(',
                                      'void NiBlendInterpolator::NormalizeWeights(',
                                      'void NiBlendInterpolator::UpdatePriorityData(',
                                      'void LoadBlendInterpolatorItem(',
                                      'bool NiBlendInterpolator__InterpArrayItem::IsEqual(',
                                      'bool NiBlendInterpolator::IsEqual(',
                                      'bool NiBlendInterpolator::RegisterStreamables(',
                                      'void NiBlendInterpolator::SetActiveTimeRange(',
                                      'void NiBlendInterpolator::ProcessClone('],
        ANIM + 'niblendinterpolator_noehsc_variant.cpp': [
            'void NiBlendInterpolator::CopyMembers(', 'void NiBlendInterpolator::LoadBinary('],
        unit('NiBlendTransformInterpolator'): ['const NiRTTI* NiBlendTransformInterpolator::GetRTTI(',
                                               'NiObject* NiBlendTransformInterpolator::MakeClone(',
                                               'void NiBlendTransformInterpolator::LoadBinary(',
                                               'bool NiBlendTransformInterpolator::UpdateTransform(',
                                               'bool NiBlendTransformInterpolator::BlendValues(',
                                               'bool NiBlendTransformInterpolator::IsEqual(',
                                               'bool NiBlendTransformInterpolator::InterpolatorIsCorrectType(',
                                               'void NiBlendTransformInterpolator::CreateCloneInPlace('],
        ANIM + 'niblendtransforminterpolator_decl_variant.cpp': ['bool NiBlendTransformInterpolator::StoreSingleValue('],
        ANIM + 'niquattransform.inl': ['bool NiQuatTransform::IsInvalid('],
        unit('NiQuatTransform'): ['void NiQuatTransform::LoadBinary(', 'void NiQuatTransform::ApplyTo('],
        'src/fallout_shared/bsbipnode.cpp': ['void NiMultiTargetTransformController::UpdateInterpolatorsAtTime('],
        unit('NiBlendQuaternionInterpolator'): ['inline NiQuaternion& NiQuaternion::operator=('],
        MAIN + 'niquaternion.cpp': ['void NiQuaternion::MakeUnitLength()'],
        MAIN + 'niquaternion_od_variant.cpp': ['void NiQuaternion::ToRotationMatrix(NiMatrix3&'],
        'src/staging/blk_00a40000_o2.cpp': ['NiObject* __cdecl NiBlendTransformInterpolator::CreateObject('],
        'src/staging/blk_00a60000_o2.cpp': ['NiQuaternion NiQuaternion::Negate()'],
        'src/fallout_shared/bgsdecalmanager.cpp': ['void NiMatrix3::SetCol(unsigned int uiIndex, float'],
        base: [sig for sig in BLEND[base] if 'CloneForTimeRange' not in sig],
        keyed: BLEND[keyed],
        unit('NiFloatInterpolator'): BLEND[unit('NiFloatInterpolator')],
        unit('NiFloatKey'): BLEND[unit('NiFloatKey')],
    }
    for name in TYPES:
        getter = 'NiRollController' if name == 'NiFloatController' else name
        parts.setdefault(unit(getter), []).append('const NiRTTI* ' + name + '::GetRTTI(')
        parts.setdefault(unit(name), []).append('void ' + name + '::GetViewerStrings(')
    parts[single].append('bool NiSingleInterpController::TargetIsRequiredType(')
    parts[multi].append('bool NiMultiTargetTransformController::TargetIsRequiredType(')
    definitions.append(section(unit('NiUVController'), 'NiUVController::NiUVController()', end='{}'))
    parts[unit('NiUVController')].extend(('NiUVController::~NiUVController()',
                                          'bool NiUVController::TargetIsRequiredType('))
    return '\n'.join((*definitions, selected_bodies(ROOT, parts)))


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the controller viewer test')
    if headers is None:
        headers = out / 'sources'
        prepare_selected_tree(ROOT, headers, [TIME, *map(unit, TYPES), unit('NiMultiTargetTransformController'),
                                             unit('NiBlendInterpolator')], 'x86')
    else:
        headers = headers.resolve()
        if not (headers / 'include/fnv_x64.h').is_file():
            raise SystemExit('Expected a prepared sources tree containing include/fnv_x64.h')

    cl, env = find_msvc('x86')
    (out / 'controller_viewer_bodies.inl').write_text(production_methods(), encoding='latin1')
    support = ROOT / 'tools/x64'
    image = out / 'controller-viewers.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
        '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(headers / 'include'),
        '/I' + str(headers / MAIN), '/I' + str(headers / ANIM), '/I' + str(out),
        str(support / 'controller_viewers_smoke.cpp'),
        str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
        *(str(support / (name + '.cpp')) for name in (
            'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_strings',
            'fnv_native_extradata', 'fnv_native_nistream_load', 'fnv_native_packed_collision',
            'fnv_native_global_new')),
        *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        'user32.lib', 'advapi32.lib',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 controller viewer test executable')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ni-libs', type=Path, default=BUILD,
                        help='Directory of precompiled Win32 scene provider libraries')
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES',
                        help='Use an existing prepared Win32 sources tree, without changing it')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-ctrl-viewers-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
