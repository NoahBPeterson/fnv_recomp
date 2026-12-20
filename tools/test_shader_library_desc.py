#!/usr/bin/env python3
"""Check Win32 borrowed shader descriptors and unsigned counts."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native


def run():
    headers = BUILD / 'sources/include'
    for name in ('NiShaderLibraryDesc.h', 'NiShaderLibrary.h', 'NiShaderLibraryMap.h'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale descriptor header: {name}')
    source = 'src/gamebryo2.2/corelibs/nimain/nishaderlibrary.cpp'
    if (BUILD / 'sources' / source).read_bytes() != (ROOT / source).read_bytes():
        raise RuntimeError('Stale shader name implementation')
    source = 'src/gamebryo2.2/corelibs/nimain/nishaderlibrarydesc.cpp'
    if (BUILD / 'sources' / source).read_bytes() != (ROOT / source).read_bytes():
        raise RuntimeError('Stale shader descriptor implementation')
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-desc-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('desc_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_library_desc_smoke.cpp'),
                str(BUILD / 'NiShaderLibraryDesc.lib'), str(BUILD / 'NiShaderLibrary.lib'),
                str(BUILD / 'NiRefObject.lib'), str(BUILD / 'NiMemObject.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader descriptor test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
