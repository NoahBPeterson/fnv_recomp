#!/usr/bin/env python3
"""Check Win32 shader selections and distant-LOD compile requests, without a D3D device."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section


def fixture():
    manager = 'src/bsshader/bsshadermanager.cpp'
    cache = 'src/gamebryo2.2/corelibs/niconsolerenderer/nid3dgpuprogramcache.cpp'
    lod = 'src/bsshader/distantlodshader.cpp'
    renderer = native('src/fallout_shared/renderer.cpp')
    for signature in ('adapterDescription = adapter.Description;', 'adapterDriver = adapter.Driver;',
                      'static_cast<unsigned short>(caps.PS20Caps.NumInstructionSlots)',
                      'adapterDescription, adapterDriver, wval40);', 'BSShaderManager_SetShadowFilter('):
        if signature not in renderer:
            raise RuntimeError('Missing adapter input: ' + signature)
    if native(lod).count('static_assert(offsetof(DistantLODShader,') != 3:
        raise RuntimeError('Missing Win32 DistantLODShader layout checks')
    return '\n'.join((
        section('src/bsshader/bsshadermanager.h', 'BSShaderManager::etShaderLevel __cdecl BSShaderManager::GetSupportedShaderLevel('),
        section(manager, 'char* BSShaderManager::GetRenderModeName()'),
        section(manager, 'void __cdecl DetectGpuVendor('),
        section(cache, 'const char* NiD3DGPUProgramCache::GetVertexShaderProfile()'),
        section(cache, 'const char* NiD3DGPUProgramCache::GetPixelShaderProfile('),
        section('src/staging/blk_004c0000_od.cpp', 'void __cdecl BSShaderManager_SetShadowFilter('),
        section('src/staging/blk_00440000_od.cpp', 'void BSShaderManager_SetUseNoiseMap('),
        section(lod, 'void DistantLODShader::LoadShaders()'),
    ))


def run():
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-levels-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        (out / 'shader_level_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'shader_levels.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/O2', '/EHsc', '/UNDEBUG', '/std:c++17',
            '/I' + temp, '/I' + str(ROOT / 'include'), str(ROOT / 'tools/x64/shader_levels_smoke.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 shader-level fixture')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
