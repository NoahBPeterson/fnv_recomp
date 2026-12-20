#!/usr/bin/env python3
"""Run the production NiSequence unit with Win32 stream and allocator providers."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section


ANIM = 'src/gamebryo2.2/corelibs/nianimation/'
TIME = 'src/gamebryo2.2/corelibs/nimain/nitimecontroller.cpp'


def target_lifetimes():
    # Keep the target controllers' unused virtuals fail-fast. Only their
    # lifetimes and reference counts are involved in a sequence link.
    fixture = section('tools/x64/extra_controller_smoke.inl', 'NiInterpController::NiInterpController() throw()',
                      'UNTESTED(bool NiSingleInterpController::TargetIsRequired(', end=')\n')
    return '\n'.join((
        section(TIME, 'static const float kNegInfinity =', end=';'),
        section(TIME, 'NiTimeController::NiTimeController()', end='{}'),
        section(TIME, 'NiTimeController::~NiTimeController()', end=';'),
        section(ANIM + 'nigeommorphercontroller.cpp', 'inline void NiInterpolator::IncRefCount(',
                'inline void NiInterpolator::DecRefCount('),
        section(ANIM + 'nitransformcontroller_o2_variant.cpp', 'const NiRTTI* NiTransformController::GetRTTI('),
        fixture.replace('UNTESTED(const NiRTTI* NiTimeController::GetRTTI() const)', ''),
    ))


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the sequence test')
    include = (headers or ni_libs / 'sources').resolve() / 'include'
    if not (include / 'fnv_x64.h').is_file():
        raise SystemExit('Expected a prepared Win32 source tree containing include/fnv_x64.h')
    (out / 'NiSequence.h').write_text(native('include/NiSequence.h'), encoding='latin1')
    (out / 'nisequence.cpp').write_text(native(ANIM + 'nisequence.cpp'), encoding='latin1')
    (out / 'sequence_targets.inl').write_text(target_lifetimes(), encoding='latin1')
    cl, env = find_msvc('x86')
    support = ROOT / 'tools/x64'
    for opt in ('Od', 'O2'):
        image = out / ('sequence-' + opt + '.exe')
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/' + opt, '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
            '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(out), '/I' + str(include), '/FI' + str(include / 'fnv_x64.h'),
            str(out / 'nisequence.cpp'), str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
            *(str(support / (name + '.cpp')) for name in (
                'sequence_smoke', 'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_strings',
                'fnv_native_extradata', 'fnv_native_nistream_load', 'fnv_native_packed_collision', 'fnv_native_global_new')),
            *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', 'user32.lib', 'advapi32.lib',
        ], cwd=out, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 sequence test executable')
        subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES', help='Existing generated Win32 source tree')
    parser.add_argument('--ni-libs', type=Path, default=BUILD, help='Precompiled Win32 provider libraries')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-sequence-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
