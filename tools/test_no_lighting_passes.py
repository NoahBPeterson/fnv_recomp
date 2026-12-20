#!/usr/bin/env python3
"""Win32 NoLighting pass construction and replacement, without a D3D device or game assets."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import NO_LIGHTING, fixture as pass_pool, native, prepare_headers, section


def fixture():
    return '\n'.join((
        native('tools/x64/fnv_native_nirefobject.inl'),
        section('src/bsshader/bsshader.cpp', 'void __cdecl ConfigureBeamStage('),
        section(NO_LIGHTING, 'template <> __forceinline NiPointer<NiD3DVertexShader>& NiPointer<NiD3DVertexShader>::operator=('),
        section(NO_LIGHTING, 'template <> __forceinline NiPointer<NiD3DPixelShader>& NiPointer<NiD3DPixelShader>::operator=('),
        section(NO_LIGHTING, 'bool BSShaderNoLighting::LoadStagesAndPasses()'),
    ))


def run():
    cl, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    # The test supplies typed, reference-counted program tokens instead of a GPU.
    prefix = (runtime / 'pass_pool_smoke.cpp').read_text(encoding='latin1').split(
        '#include "pass_pool.inl"')[0]
    for header in ('NiD3DShaderProgram.h', 'NiD3DPixelShader.h', 'NiD3DVertexShader.h'):
        prefix = prefix.replace(f'#include "{header}"', '')
    with TemporaryDirectory(prefix='fnv-no-lighting-') as job:
        out = Path(job)
        prepare_headers(out, runtime)
        (out / 'pass_pool.inl').write_text(pass_pool(), encoding='latin1')
        (out / 'no_lighting_passes.inl').write_text(fixture(), encoding='latin1')
        source = out / 'no_lighting_passes.cpp'
        source.write_text(prefix + '\n#include "no_lighting_passes_smoke.inl"\n', encoding='latin1')
        exe = out / 'no_lighting_passes.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/std:c++17',
            '/I' + str(out), '/I' + str(runtime), str(source),
            str(runtime / 'fnv_native_allocator.cpp'), '/Fe:' + str(exe),
            '/link', '/INCREMENTAL:NO', '/MACHINE:X86', '/OPT:REF',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('NoLighting pass fixture is not x86')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
