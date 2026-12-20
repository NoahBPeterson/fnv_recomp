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
    parts = {
        TIME: ['char* __cdecl BuildAppTimeOrInitString(const char* pcPrefix',
               'char* __cdecl NiTimeController_GetViewerString(const char* pcPrefix',
               'void NiTimeController::GetViewerStrings('],
    }
    for name in TYPES:
        getter = 'NiRollController' if name == 'NiFloatController' else name
        parts.setdefault(unit(getter), []).append('const NiRTTI* ' + name + '::GetRTTI(')
        parts.setdefault(unit(name), []).append('void ' + name + '::GetViewerStrings(')
    return '\n'.join((*definitions, selected_bodies(ROOT, parts)))


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the controller viewer test')
    if headers is None:
        headers = out / 'sources'
        prepare_selected_tree(ROOT, headers, [TIME, *map(unit, TYPES)], 'x86')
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
        '/I' + str(headers / MAIN), '/I' + str(out),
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
