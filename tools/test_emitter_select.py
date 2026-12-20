#!/usr/bin/env python3
"""Exercise Win32 particle-controller selection with the production scalar and blend methods."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_blend_stream import ANIM, PARTS as BLEND, SCALAR_BLEND_UPDATES, blend_viewer_bodies
from test_pass_pool import section
from x64_sources import prepare_selected_tree


PARTICLE = 'src/gamebryo2.2/corelibs/niparticle/'
EMITTER = PARTICLE + 'nipsysemitterctlr.cpp'
MAIN = 'src/gamebryo2.2/corelibs/nimain/'
BLENDS = ANIM + 'niblendinterpolator.cpp'
KEYED = ANIM + 'nikeybasedinterpolator_o2_variant.cpp'


def production_methods():
    parts = {path: BLEND[path] for path in (
        KEYED, BLENDS, ANIM + 'niblendinterpolator_ehsc_noehsc_variant.cpp',
        ANIM + 'niblendfloatinterpolator.cpp', ANIM + 'niblendboolinterpolator.cpp',
        ANIM + 'nifloatinterpolator.cpp', ANIM + 'niboolinterpolator.cpp', ANIM + 'nifloatkey.cpp',
        'src/bsshader/imagespaceeffectparam.h')}
    base = ANIM + 'niinterpolator.cpp'
    single = ANIM + 'nisingleinterpcontroller.cpp'
    parts[base] = [sig for sig in BLEND[base] if 'CloneForTimeRange' not in sig]
    parts[single] = (
        'const NiRTTI* NiSingleInterpController::GetRTTI(',
        'unsigned short NiSingleInterpController::GetTargetCount(',
        'const char* NiSingleInterpController::GetTargetName(',
        'unsigned short NiSingleInterpController::GetTargetIndex(const char*',
        'unsigned short NiSingleInterpController::GetTargetIndex(const NiFixedString&',
        'NiInterpolator* NiSingleInterpController::GetInterpolator(',
        'void NiSingleInterpController::AdvanceControllerTime(',
        'void NiSingleInterpController::SetActiveTimeRange(')
    parts[ANIM + 'niblendinterpolator_noehsc_variant.cpp'] = (
        'void NiBlendInterpolator::LoadBinary(', 'void NiBlendInterpolator::CopyMembers(')
    parts[EMITTER] = (*BLEND[EMITTER],
                      'const NiRTTI* NiPSysEmitterCtlr::GetRTTI(',
                      'unsigned short NiPSysEmitterCtlr::GetTargetCount(',
                      'const char* NiPSysEmitterCtlr::GetTargetName(',
                      'unsigned short NiPSysEmitterCtlr::GetTargetIndex(const char*',
                      'NiInterpolator* NiBlendInterpolator::GetInterpolator(',
                      'NiInterpolator* NiPSysEmitterCtlr::GetInterpolator(',
                      'void NiPSysEmitterCtlr::SetInterpolator(',
                      'void NiPSysEmitterCtlr::AdvanceControllerTime(',
                      'void NiPSysEmitterCtlr::SetActiveTimeRange(',
                      'NiInterpolator* NiPSysEmitterCtlr::GetInterpolatorAtIndex(',
                      'NiBlendInterpolator* NiPSysEmitterCtlr::GetBlendInterpolator(',
                      'bool NiPSysEmitterCtlr::ControlsTransform(',
                      'NiBoolInterpolator* NiPSysEmitterCtlr::GetActiveInterpolator(',
                      'void NiTPrimitiveSet_float_::Reallocate(', 'void NiTPrimitiveSet_float_::PushBack(',
                      'void NiPSysEmitterCtlr::EmitParticles(', 'void NiPSysEmitterCtlr::Update(')
    parts[MAIN + 'nitimecontroller.cpp'] = ('bool NiTimeController::DontDoUpdate(',)
    parts[MAIN + 'niparticles.cpp'] = (
        'const NiRTTI* NiParticles::GetRTTI(', 'void NiParticles::GetViewerStrings(')
    parts[PARTICLE + 'niparticlesystem.cpp'] = (
        'const NiRTTI* NiParticleSystem::GetRTTI(', 'void NiParticleSystem::GetViewerStrings(')
    parts[PARTICLE + 'nipsysmodifierboolctlr_o2_nood_variant.cpp'] = (
        'const NiRTTI* NiPSysModifierCtlr::GetRTTI(',)
    parts[PARTICLE + 'nipsysemitterctlr_od_variant.cpp'] = (
        'NiFloatInterpolator* NiPSysEmitterCtlr::GetBirthRateInterpolator(',)
    definitions = [
        section('src/gamebryo2.2/corelibs/nisystem/console/nisystem.cpp', 'int NiStricmp('),
        section(single, 'const unsigned short NiInterpController::INVALID_INDEX', end=';'),
        section(EMITTER, 'const char* const NiPSysEmitterCtlr::ms_pcBirthRate', end=';'),
        section(EMITTER, 'const char* const NiPSysEmitterCtlr::ms_pcEmitterActive', end=';'),
        section(EMITTER, 'unsigned short DAT_011ae75c', end=';'),
        section(EMITTER, 'static const float kNegInfinity', end=';'),
        section(ANIM + 'niinterpcontroller.cpp', 'const float NiInterpController::INVALID_TIME', end=';'),
        section(MAIN + 'nitimecontroller.h', 'inline void NiTimeController::SetForceUpdate(',
                'inline bool GetControllerComputeScaledTime(', end='}'),
        section('src/bsshader/imagespacemanager.cpp', 'inline NiUpdateData::NiUpdateData(float time)', end='{}'),
        section(ANIM + 'nigeommorphercontroller.cpp', 'inline void NiInterpolator::IncRefCount(',
                'inline void NiInterpolator::DecRefCount('),
        section(base, 'const unsigned char NiInterpolator::INVALID_BOOL', end=';'),
        section(base, 'const float NiInterpolator::INVALID_FLOAT', end=';'),
        section(BLENDS, 'const float NiBlendInterpolator::INVALID_TIME', end=';'),
        section(ANIM + 'niblendinterpolator_noehsc_variant.cpp', 'unsigned char NiBlendInterpolator::ms_ucArrayGrowBy',
                end=';'),
        blend_viewer_bodies(),
        section('src/staging/blk_00a20000_o2.cpp', 'inline NiFloatInterpolator::NiFloatInterpolator()', end='{}'),
        section(ANIM + 'nifloatinterpolator.cpp', 'NiFloatInterpolator::NiFloatInterpolator(float', end='{}'),
        section('src/fallout_shared/tesimagespacemodifier.cpp', 'NiFloatInterpolator::~NiFloatInterpolator()', end=';'),
        section(ANIM + 'niboolkey.cpp', 'unsigned char __cdecl NiTrackSampling::SampleBool('),
    ]
    for name, path in (('NiInterpolator', base), ('NiKeyBasedInterpolator', KEYED)):
        definitions.append(section(path, 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
        definitions.append(section(path, name + '::~' + name + '()', end=';'))
    for name in ('NiFloatInterpolator', 'NiBoolInterpolator', 'NiBlendInterpolator',
                 'NiBlendFloatInterpolator', 'NiBlendBoolInterpolator'):
        definitions.append(section(ANIM + name.lower() + '.cpp', 'const NiRTTI ' + name + '::ms_RTTI(', end=';'))
    definitions.extend((
        section(MAIN + 'nitimecontroller.cpp', 'NiTimeController::NiTimeController()', end='{}'),
        section(MAIN + 'nitimecontroller.cpp', 'NiTimeController::~NiTimeController()', end=';'),
        section(ANIM + 'niinterpcontroller.cpp', 'NiInterpController::NiInterpController() throw()'),
        section(ANIM + 'niinterpcontroller.cpp', 'NiInterpController::~NiInterpController()', end=';'),
    ))
    fixture = section('tools/x64/extra_controller_smoke.inl', '#define UNTESTED(method)',
                      'UNTESTED(bool NiSingleInterpController::TargetIsRequired(', end=')\n')
    fixture = fixture.replace('UNTESTED(const NiRTTI* NiTimeController::GetRTTI() const)', '')
    fixture = fixture.replace('UNTESTED_INTERP(NiSingleInterpController)', '')
    return '\n'.join((*definitions, selected_bodies(ROOT, parts), selected_bodies(ROOT, SCALAR_BLEND_UPDATES), fixture))


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(lib.is_file() for lib in libs):
        raise SystemExit('Run tools/build_niobject.py before the emitter selector test')
    if headers is None:
        headers = out / 'sources'
        prepare_selected_tree(ROOT, headers, [BLENDS, EMITTER], 'x86')
    headers = headers.resolve()
    if not (headers / ANIM / 'niblendinterpolator_types_NiBlendInterpolator__InterpArrayItem.h').is_file():
        raise SystemExit('Expected a generated tree containing the blend item layout')
    (out / 'emitter_bodies.inl').write_text(production_methods(), encoding='latin1')
    cl, env = find_msvc('x86')
    support = ROOT / 'tools/x64'
    image = out / 'emitter-select.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
        '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(headers / 'include'), '/FI' + str(headers / 'include/fnv_x64.h'),
        '/I' + str(headers / ANIM), '/I' + str(out),
        str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
        *(str(support / (name + '.cpp')) for name in (
            'emitter_select_smoke', 'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_load',
            'fnv_native_nistream_strings', 'fnv_native_extradata', 'fnv_native_packed_collision', 'fnv_native_global_new')),
        *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', 'user32.lib', 'advapi32.lib',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a native Win32 emitter test')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES', help='Existing generated Win32 source tree')
    parser.add_argument('--ni-libs', type=Path, default=BUILD, help='Precompiled Win32 provider libraries')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-emitter-select-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
