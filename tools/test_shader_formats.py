#!/usr/bin/env python3
"""Win32 shader manager format bytes, startup copy and attenuation map; no renderer required."""

from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import time

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section
from x64_sources import prepare_selected_tree

MANAGER = 'src/bsshader/bsshadermanager_nogf_variant.cpp'
BASE = 'src/gamebryo2.2/corelibs/nimain/'
FORMATS = BASE + 'console/nipoint3_console.cpp'


def legacy_formats():
    pixels = BASE + 'nipixelformat.cpp'
    return '\n'.join((
        '#include "NiPixelFormatConstants.h"',
        section(pixels, 'namespace {', 'const NiPixelFormat DAT_011aaa80(', end=';'),
        section(pixels, 'void NiPixelFormat::NiPixelFormat_ConvertOldPixelFormat('),
    ))


def fixture():
    return '\n'.join((
        '#include <math.h>',
        '#include "NiPixelFormat.h"',
        '#include "NiTexture.h"',
        '#include "src/bsshader/bsshadermanager.h"',
        section(BASE + 'nipoint3.cpp', 'unsigned int* NiPoint3_ms_pSqrtTable =', end=';'),
        section(MANAGER, 'NiTexture::TextureFormatPreferences DAT_011a9598 =', end='\n};'),
        section(MANAGER, 'extern const NiPixelFormat DAT_011aaac8(', end=';'),
        section(MANAGER, 'extern const NiPixelFormat DAT_011aa2e8(', end=';'),
        legacy_formats(),
        section(MANAGER, '__forceinline float AttenuationCoordinate(', '__forceinline unsigned char ToByte('),
        'static void FillAttenuation(unsigned char* pixel) {',
        section(MANAGER, '    float staged16;', '    float staged18;', end=';'),
        '    int loopIndex0, loopIndex2;',
        section(MANAGER, '    for (loopIndex0 = 0; 128 > loopIndex0;', end='\n        }'),
        '}',
    ))


def run():
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-formats-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [FORMATS, 'src/bsshader/bsshadermanager.h'], 'x86')
        (out / 'shader_format_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'shader_formats.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17',
            '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
            '/I' + str(out / 'src/bsshader'), str(out / FORMATS),
            str(ROOT / 'tools/x64/shader_formats_smoke.cpp'), '/Fe:' + str(exe),
            '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Shader format fixture is not Win32')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
        finally:
            # Windows sometimes holds the image briefly after process exit.
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    run()
