#!/usr/bin/env python3
"""Exercise the SkinShader preset and virtual creation call against the real x86 pools."""

import re
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import fixture as pass_pool, native, prepare_headers, section

SKIN = 'src/staging/blk_00c00000_o2.cpp'
LIGHTING = 'src/bsshader/lighting30shader.h'
SHADERS = 'src/bsshader/bsdistanttreeshader.cpp'


def fixture():
    skin = section(SKIN, 'namespace fnv_00c124c0 {', end='\n}  // namespace fnv_00c124c0')
    # External mask storage is not an input to the preset. Record its outputs
    # explicitly, never add these declarations to the production libraries.
    slots = re.findall(r'^extern int (DAT_[0-9a-f]+);$', skin, re.M)
    if len(set(slots)) != 58:
        raise RuntimeError('Expected 58 mask destinations')
    masks = 'namespace fnv_00c124c0 {\n' + ''.join(f'int {key};\n' for key in slots)
    masks += 'int* const masks[] = {' + ','.join('&' + key for key in sorted(slots)) + '};\n}'
    shared = (ROOT / 'src/bsshader/skinshader_passes.h').read_text(encoding='latin1')
    return '\n'.join((
        shared[shared.index('namespace SkinShaderPasses'):],
        section(LIGHTING, 'inline void NiD3DPass::IncRefCount()', end='}'),
        section(LIGHTING, 'inline void NiD3DPass::DecRefCount('),
        section(LIGHTING, 'inline void NiD3DPass::SetRenderState('),
        section('src/nid3dpass.h', 'void NiD3DPass::SetAlphaBlendMode('),
        native('tools/x64/fnv_native_nirefobject.inl'),
        section(SHADERS, 'inline void NiD3DVertexShader::IncRefCount(',
                'inline void NiD3DPixelShader::DecRefCount(', end='}'),
        section(SKIN, 'template <class T> inline NiPointer<T>& NiPointer<T>::operator=(T*',
                'template <class T> inline T* NiPointer<T>::operator->()', end='}'),
        section('src/bsshader/bsshader.cpp', 'void __cdecl ConfigureBeamStage('),
        section(SKIN, 'namespace SkinShaderPasses {', end='\n}  // namespace fnv_00c12480'),
        section('src/staging/blk_00bc0000_o2.cpp', 'static void ReleaseSkinShaderPasses()'),
        'NiPointer<NiTexture> DAT_011f9534;',
        skin,
        masks,
    ))


def run():
    cl, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    prefix = (runtime / 'pass_pool_smoke.cpp').read_text(encoding='latin1').split(
        'static void CheckSetup(')[0]
    with TemporaryDirectory(prefix='fnv-skin-passes-') as job:
        out = Path(job)
        prepare_headers(out, runtime)
        pending = ['NiTexture.h']
        while pending:
            name = pending.pop()
            if (out / name).exists() or not (ROOT / 'include' / name).is_file():
                continue
            if Path(name).name != name:
                raise RuntimeError(f'Unexpected header path {name}')
            header = native('include/' + name)
            (out / name).write_text(header, encoding='latin1')
            pending.extend(re.findall(r'(?m)^\s*#\s*include\s*"([^"]+)"', header))
        (out / 'pass_pool.inl').write_text(pass_pool(), encoding='latin1')
        (out / 'skin_passes.inl').write_text(fixture(), encoding='latin1')
        source = out / 'skin_passes.cpp'
        source.write_text(prefix + '\n#include "skin_passes_smoke.inl"\n', encoding='latin1')
        exe = out / 'skin_passes.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/std:c++17',
            '/I' + str(out), '/I' + str(runtime), str(source),
            str(runtime / 'fnv_native_allocator.cpp'), '/Fe:' + str(exe),
            '/link', '/INCREMENTAL:NO', '/MACHINE:X86', '/OPT:REF',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Skin pass fixture is not x86')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
