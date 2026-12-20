#!/usr/bin/env python3
"""Check Win32 factory map collision, iteration and key ownership with the game allocator."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native


def run():
    headers = BUILD / 'sources/include'
    for name in ('NiShaderFactory.h', 'NiFixedString.h', 'NiGlobalConstantMap.inl'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale factory provider header: {name}')
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-map-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('map_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_global_map_smoke.cpp'),
                str(BUILD / 'NiGlobalConstantMap.lib'), str(BUILD / 'NiStrings.lib'),
                str(BUILD / 'NiMemObject.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader map test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
