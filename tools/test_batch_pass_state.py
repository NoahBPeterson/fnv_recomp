#!/usr/bin/env python3
"""Check Win32 pass transitions against recording shader/device boundaries."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-batch-pass-state-test'
BATCH = 'src/bsshader/bsbatchrenderer.cpp'


def fixture():
    target = OUT / BATCH
    target.parent.mkdir(parents=True, exist_ok=True)
    source = port_source((ROOT / BATCH).read_text(encoding='latin1'), BATCH, 'x86')
    target.write_text(source, encoding='latin1')
    start = source.index('namespace BSBatchPass')
    end = source.index('\n}', start) + 2
    return source[start:end] + '\n' + selected_bodies(OUT, {BATCH: (
        'void __cdecl BSBatchRenderer_EndPass(', 'void __cdecl SetShaderPass(',
    )})


def run():
    cl, env = find_msvc('x86')
    bodies = fixture()
    (OUT / 'pass_state_bodies.inl').write_text(bodies, encoding='latin1')
    image = OUT / 'batch-pass-state.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
        '/I' + str(OUT), '/I' + str(ROOT / 'src/bsshader'),
        str(ROOT / 'tools/x64/batch_pass_state_smoke.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 pass-state test executable')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
