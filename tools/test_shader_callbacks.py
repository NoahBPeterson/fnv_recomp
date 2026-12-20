#!/usr/bin/env python3
"""Isolated x86 shader dispatch, interface order and water-pass tests (no D3D device)."""

import subprocess
import time
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section

SHADER = 'src/bsshader/'
MANAGER = SHADER + 'bsshadermanager.cpp'
ACCUM = SHADER + 'bsshaderaccumulator.cpp'
STAGED = 'src/staging/blk_00b60000_o2.cpp'
WATER = 'src/staging/blk_00b80000_o2.cpp'


def fixture():
    return '\n'.join((
        section(MANAGER, 'namespace ShaderCallbacks'),
        section(MANAGER, 'unsigned int DAT_011f91b8 =', end=';'),
        section(MANAGER, 'void ShaderCallbacks::Initialize()'),
        section(MANAGER, 'void BSShaderManager::SetRenderMode('),
        section(ACCUM, 'bool BSShaderAccumulator::RegisterObject('),
        section(ACCUM, 'bool __cdecl InsertNodeAtHead('),
        section(ACCUM, 'void BSShaderAccumulator::RenderTiles('),
        section(ACCUM, 'void __cdecl BSShaderAccumulator_FinishAccumulating_Interface('),
        section(ACCUM, 'void __cdecl BSShaderAccumulator_FinishAccumulating_Standard('),
        section(STAGED, 'void BSShaderAccumulator::FinishAccumulatingPreResolveDepth()'),
        section(STAGED, 'void BSShaderAccumulator::FinishAccumulatingPostResolveDepth()'),
        section(STAGED, 'void BSShaderAccumulator::FinishAccumulating()'),
        section(STAGED, 'bool BSShaderAccumulator::GetWaterRefractionPassWithinRange('),
        section(WATER, 'bool BSBatchRenderer::HasListedItemInRange('),
    ))


def main():
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-callback-') as folder:
        out = Path(folder)
        (out / 'callbacks.inl').write_text(fixture(), encoding='latin1')
        env.update(TEMP=folder, TMP=folder)
        exe = out / 'callback.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2',
            '/I' + folder, '/I' + str(ROOT / SHADER),
            str(ROOT / 'tools/x64/shader_callbacks_smoke.cpp'),
            '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected x86 callback test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)
        finally:
            # Windows can retain the image mapping briefly after exit.
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    main()
