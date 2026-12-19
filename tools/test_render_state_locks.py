#!/usr/bin/env python3
"""Run the Win32 shader lock table and state setters through the native DX9 bridge."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-render-state-lock-test'
UNIT = 'src/bsshader/shaderbuffer.cpp'


def fixture():
    source = port_source((ROOT / UNIT).read_text(encoding='latin1'), UNIT, 'x86')
    start = source.index('extern NiRenderer* DAT_011f9508;')
    end = source.index('\n}', source.index('void __cdecl BSRenderState_SetDepthBias(', start))
    setters = source[start:end + 2]
    if 'FnvStartup::SetRenderState(device, state, value);' not in setters:
        raise RuntimeError('Expected the native render-state bridge')
    for check in ('PC render state lock counts', 'PC render state lock indices',
                  'PC renderer state', 'D3D depth bias payload'):
        if not any('static_assert(' in line and check in line for line in setters.splitlines()):
            raise RuntimeError(f'Missing native shader check: {check}')
    bridge = (ROOT / 'tools/x64/fnv_native_dx9_renderer.inl').read_text(encoding='latin1')
    start = bridge.index('void SetRenderState(DX9RenderState* state,')
    end = bridge.index('\n}', start)
    return 'namespace FnvStartup {\n' + bridge[start:end + 2] + '\n}\n' + setters + '\n'


def run():
    cl, env = find_msvc('x86')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'render_state_lock_bodies.inl').write_text(fixture(), encoding='latin1')
    image = OUT / 'render-state-locks.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
        '/I' + str(OUT), '/I' + str(ROOT / 'src/bsshader'),
        str(ROOT / 'tools/x64/render_state_locks_smoke.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 render-state test executable')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
