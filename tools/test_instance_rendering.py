#!/usr/bin/env python3
"""Win32 instance-renderer storage lifetime using the real shader setting and allocator."""

from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess
import time

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, prepare_headers, section

PASS = 'src/gamebryo2.2/corelibs/niconsolerenderer/nid3dpass.cpp'
BATCH = 'src/bsshader/bsbatchrenderer.cpp'


def fixture():
    return '\n'.join((
        'namespace BSStageState {',
        section(PASS, '    unsigned int maxBlendStages =', end=';'),
        '}',
        section(PASS, 'void __cdecl NiD3DPass_SetMaxTextureBlendStages('),
        section(BATCH, 'void* BSInstanceRendering::operator new(', 'BSInstanceRendering::~BSInstanceRendering()'),
    ))


def run():
    cl, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    with TemporaryDirectory(prefix='fnv-instance-') as temp:
        env.update(TMP=temp, TEMP=temp)
        out = Path(temp)
        prepare_headers(out, runtime)
        for header in ('BSInstanceRendering.h', 'BSShaderStage.h'):
            (out / header).write_text(native('include/' + header), encoding='latin1')
        (out / 'instance_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'instance.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17', '/I' + temp, '/I' + str(runtime),
            str(runtime / 'instance_rendering_smoke.cpp'), str(runtime / 'fnv_native_allocator.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected Win32 instance-renderer test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
        finally:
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
