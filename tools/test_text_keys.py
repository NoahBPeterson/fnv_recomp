#!/usr/bin/env python3
"""Exercise the Win32 NiTextKeyExtraData unit with native streams and fixed strings."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section


ANIM = 'src/gamebryo2.2/corelibs/nianimation/'
EXTRA = 'src/gamebryo2.2/corelibs/nimain/niextradata.cpp'


def text_key_sources(out):
    # Shared with the sequence test, where a linked text object needs its
    # real vtable and destructor even when its array is empty.
    units = ('nitextkey.cpp', 'nitextkeyextradata.cpp', 'nitextkeyextradata_noehsc_variant.cpp')
    headers = ('include/NiExtraDataViewer.h', 'include/NiTextKeyExtraData.h', ANIM + 'nitextkey_decls.h')
    for path in (*headers, *(ANIM + unit for unit in units)):
        (out / Path(path).name).write_text(native(path), encoding='latin1')
    extra = out / 'text_key_base.cpp'
    extra.write_text('\n'.join((
        '#include "NiExtraData.h"',
        '#include "NiViewerStrings.h"',
        '#include "NiExtraDataViewer.h"',
        '#include "fnv_native_extra_types.h"',
        section(EXTRA, 'void NiExtraData::CopyMembers_00a7b330('),
    )), encoding='latin1')
    return [extra, *(out / unit for unit in units)]


def run(out, headers, ni_libs):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the text key test')
    include = (headers or ni_libs / 'sources').resolve() / 'include'
    if not (include / 'fnv_x64.h').is_file():
        raise SystemExit('Expected a prepared Win32 source tree containing include/fnv_x64.h')
    units = text_key_sources(out)
    cl, env = find_msvc('x86')
    support = ROOT / 'tools/x64'
    for opt in ('Od', 'O2'):
        image = out / ('text-keys-' + opt + '.exe')
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/' + opt, '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
            '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(out), '/I' + str(include), '/I' + str(support),
            '/FI' + str(include / 'fnv_x64.h'), *map(str, units), str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
            *(str(support / (name + '.cpp')) for name in (
                'text_keys_smoke', 'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_strings',
                'fnv_native_extradata', 'fnv_native_nistream_load', 'fnv_native_packed_collision', 'fnv_native_global_new')),
            *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', 'user32.lib', 'advapi32.lib',
        ], cwd=out, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 text key test executable')
        subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES', help='Existing generated Win32 source tree')
    parser.add_argument('--ni-libs', type=Path, default=BUILD, help='Precompiled Win32 provider libraries')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-text-keys-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
