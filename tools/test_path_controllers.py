#!/usr/bin/env python3
"""Win32 NiPathController and NiLookAtController stream regression using the compiled scene providers."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_pass_pool import section
from test_uv_controller import ANIM, MAIN
from x64_sources import prepare_selected_tree


TIME = MAIN + 'nitimecontroller.cpp'
PATH = ANIM + 'nipathcontroller.cpp'
LOOK = ANIM + 'nilookatcontroller.cpp'


def stream_methods(cls):
    return tuple(f'{result} {cls}::{name}(' for result, name in (
        ('void', 'LoadBinary'), ('void', 'LinkObject'), ('bool', 'RegisterStreamables'),
        ('void', 'SaveBinary'), ('bool', 'IsEqual')))


def production_methods():
    header = MAIN + 'nitimecontroller.h'
    return '\n'.join((
        section(header, 'inline NiTimeController* NiObjectNET::GetControllers()',
                'inline unsigned int NiStream::GetFileVersion() const', end=' }'),
        section(header, 'template <class T> void NiBinaryStreamLoad(',
                'template <class T> void ReadBinaryValue('),
        section(TIME, 'template <class T> inline void BinarySave_a6d730(',
                'template <class T> inline void Save_a6d730('),
        section('src/generated/global_object_initializers_o2.cpp', 'const NiRTTI NiPosData::ms_RTTI(', end=';'),
        selected_bodies(ROOT, {
            TIME: stream_methods('NiTimeController'),
            LOOK: stream_methods('NiLookAtController'),
            PATH: (*stream_methods('NiPathController'), 'float NiPathController::GetTotalPathLength(',
                   'float NiPathController::PathLength(', 'float NiPathController::PathSpeed(',
                   'void NiPathController::GetPathKeyData('),
            'src/staging/blk_00a20000_o2.cpp': ('void __cdecl NiLinPosKey_InterpolateD1(',),
            'src/staging/blk_00a20000_o2_decl_variant.cpp': ('float __cdecl NiNoInterp::Curvature(',),
            ANIM + 'nipathinterpolator.cpp': ('const NiRTTI* NiPosData::GetRTTI(',),
            ANIM + 'niposdata.cpp': ('NiPosData::~NiPosData()', 'bool NiPosData::IsEqual(',
                                    'void NiPosData::SetKeys('),
        }),
    ))


def check_layouts(cl, env, out, headers):
    # Compile the generated checks against both the real and a deliberately
    # wrong member offset. Never edit the generated sources or game headers.
    for source, name, original, wrong in (
        (LOOK, 'NiLookAtController', 'm_pkLookAt) == 0x38', 'm_pkLookAt) == 0x34'),
        (PATH, 'NiPathController', 'm_spPctData) == 0x44', 'm_spPctData) == 0x40'),
    ):
        generated = (headers / source).read_text(encoding='latin1')
        start = generated.index(f'static_assert(sizeof({name})')
        assertion = generated[start:generated.index(';', start) + 1]
        if assertion.count(original) != 1:
            raise RuntimeError(f'Missing {name} generated offset assertion')
        probe = out / (name + '_layout.cpp')
        for negative in (False, True):
            check = assertion.replace(original, wrong) if negative else assertion
            probe.write_text(f'#include <cstddef>\n#include "{name}.h"\n{check}\n', encoding='latin1')
            result = subprocess.run([
                cl, '/nologo', '/std:c++17', '/Zs', '/FIintrin.h',
                '/I' + str(headers / 'include'), str(probe),
            ], cwd=out, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')
            errors = [line for line in result.stdout.splitlines() if 'error C' in line]
            if negative:
                if not result.returncode or len(errors) != 1 or 'C2338' not in errors[0] or name not in errors[0]:
                    raise RuntimeError(f'{name} wrong offset did not fail as expected: {result.stdout}')
            elif result.returncode:
                raise RuntimeError(result.stdout)
    print('Win32 controller layouts: real offsets compiled, both wrong offsets rejected')


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the path controller test')
    if headers is None:
        headers = out / 'sources'
        prepare_selected_tree(ROOT, headers, [LOOK, PATH], 'x86')
    else:
        headers = headers.resolve()
        if not (headers / 'include/fnv_x64.h').is_file():
            raise SystemExit('Expected a prepared sources tree containing include/fnv_x64.h')

    cl, env = find_msvc('x86')
    check_layouts(cl, env, out, headers)
    (out / 'path_controller_bodies.inl').write_text(production_methods(), encoding='latin1')
    support = ROOT / 'tools/x64'
    image = out / 'path-controllers.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
        '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(headers / 'include'),
        '/I' + str(headers / MAIN), '/I' + str(out),
        str(support / 'path_controllers_smoke.cpp'),
        str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
        *(str(support / (name + '.cpp')) for name in (
            'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_strings',
            'fnv_native_extradata', 'fnv_native_nistream_load', 'fnv_native_packed_collision',
            'fnv_native_global_new')),
        *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        'user32.lib', 'advapi32.lib',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 path controller test executable')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--ni-libs', type=Path, default=BUILD,
                        help='Directory of precompiled Win32 scene provider libraries')
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES',
                        help='Use an existing prepared Win32 sources tree, without changing it')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-path-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
