#!/usr/bin/env python3
"""Run the Win32 shader descriptor chain, cast and reload decisions without DX9."""

import subprocess
import time
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section


def run():
    header = 'src/gamebryo2.2/corelibs/nimain/nishader.h'
    fixture = '\n'.join((
        section(header, '__forceinline bool NiShader::IsKindOfType('),
        section(header, 'NiShader* NiShader::DynamicCast(const NiRTTI*'),
        section('src/bsshader/bsshadermanager.cpp', 'void __cdecl BSShaderManager_ReloadShaders()'),
    ))
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-rtti-') as tmp:
        out = Path(tmp)
        runtime = ROOT / 'tools/x64'
        (out / 'reload.inl').write_text(fixture, encoding='latin1')
        descriptors = out / 'descriptors.cpp'
        descriptors.write_text('#include "fnv_native_nirtti.inl"\n#include "NiShaderRTTI.inl"\n',
                               encoding='ascii')
        exe = out / 'shader_rtti.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/W4', '/WX', '/UNDEBUG', '/EHsc', '/std:c++17',
            '/I' + str(out), '/I' + str(ROOT / 'include'), '/I' + str(runtime),
            str(runtime / 'shader_rtti_smoke.cpp'), str(descriptors),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 shader test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)
        finally:
            # Retry only a sharing lock on the recently exited test image.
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
