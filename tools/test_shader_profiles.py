#!/usr/bin/env python3
"""Run the PC D3DX9_38 calls with the installed x86 DLL, without the game or a GPU."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import argparse

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image


def run(device=False):
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-profile-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('profile_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/I' + str(ROOT / 'include'), str(ROOT / 'tools/x64/shader_profile_smoke.cpp'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader profile test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)
        if device:
            from build_niobject import BUILD
            exe = Path(tmp) / 'texture_device.exe'
            subprocess.run([
                cl, '/nologo', '/MT', '/O2', '/EHsc', '/std:c++17', '/UNDEBUG',
                '/I' + str(ROOT / 'include'), str(ROOT / 'tools/x64/d3dx_texture_smoke.cpp'),
                str(ROOT / 'tools/x64/fnv_d3d9_device.cpp'), str(BUILD / 'NiD3DXShader.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO', 'd3d9.lib', 'user32.lib',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 D3DX texture test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=30)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('--device', action='store_true', help='Also verify texture readback on a hidden D3D9 device.')
    run(parser.parse_args().device)
