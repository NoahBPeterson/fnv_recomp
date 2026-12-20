#!/usr/bin/env python3
"""Exercise the real BSMenu error reporting object against Gamebryo's factory state."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_native_modules import MODULE_BUILD
from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native


def run():
    headers = BUILD / 'sources/include'
    for name in ('NiShaderFactory.h', 'NiShaderError.h', 'NiShaderFactoryState.inl'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale factory provider header: {name}')
    reporter = 'src/bsmenu/shader_o2_variant.cpp'
    if (MODULE_BUILD / 'sources' / reporter).read_text(encoding='latin1') != native(reporter):
        raise RuntimeError('Stale BSMenu reporter')
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-errors-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('report_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_errors_smoke.cpp'),
                str(MODULE_BUILD / 'BSMenu.lib'), str(BUILD / 'NiShaderFactoryState.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader error test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
