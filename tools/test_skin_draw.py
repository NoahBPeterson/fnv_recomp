#!/usr/bin/env python3
"""Win32 skinned batch/geometry collector/indexed draw test using a recording device."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import RENDERER, section
from x64_sources import prepare_selected_tree

BATCH = 'src/bsshader/bsbatchrenderer.cpp'
GROUPS = RENDERER + 'nid3dgeometrygroupmanager.cpp'
DRAW = RENDERER + 'niconsolerenderer.cpp'
BOUND = 'src/gamebryo2.2/corelibs/nimain/nibound.cpp'


def fixture():
    return '\n'.join((
        section(BOUND, 'NiBound::NiBound() = default;', end=';'),
        section(BOUND, 'NiBound DAT_011f4288;', end=';'),
        section('include/NiSkinMatrices.inl', 'void* __cdecl NiAlignedAlloc(', end=';'),
        section('include/NiSkinMatrices.inl', 'void __cdecl _NiAlignedFree(void* pvMem)'),
        section(DRAW, 'void NiDX9Renderer::PurgeSkinInstance('),
        section('include/NiSkinMatrices.inl', 'static void ReserveBoneMatrices('),
        section(GROUPS, 'bool __stdcall ProcessCollector('),
        section(GROUPS, 'bool __fastcall NiD3DGeometryGroupManager_AddObjectToGroup('),
        section(DRAW, '#ifndef _WIN64\nconstexpr bool partitionBufferLayout =', 'void NiDX9Renderer::DrawPartition('),
        section(BATCH, 'bool __cdecl BSShaderAccumulator_IsShadowPass('),
        'namespace fnv_00b99110 {',
        section(BATCH, '#ifndef _WIN64\nconstexpr bool skinnedDrawLayout =', '// @fnv 0x00b99110'),
        '}',
    ))


def run():
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-skin-draw-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [BATCH, GROUPS, DRAW], 'x86')
        (out / 'skin_draw_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'skin_draw.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17',
            '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
            '/I' + str(ROOT / 'tools/x64'), str(ROOT / 'tools/x64/skin_draw_smoke.cpp'),
            str(ROOT / 'tools/x64/fnv_native_allocator.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Skinned draw fixture is not Win32')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
