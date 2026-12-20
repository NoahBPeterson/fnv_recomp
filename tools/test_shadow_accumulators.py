#!/usr/bin/env python3
"""Win32 shadow controls and pool lifetime; records objects, not a rendered frame."""

import subprocess
import time
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section


def fixture():
    manager = 'src/bsshader/bsshadermanager.cpp'
    scripts = 'src/fallout_shared/tesscriptfunctions.cpp'
    pool = 'src/staging/blk_00b40000_o2.cpp'
    light = 'src/staging/blk_00b80000_o2.cpp'
    return '\n'.join((
        section('src/bsshader/bsshadermanager.h', 'BSShaderManager::etShaderLevel __cdecl BSShaderManager::GetSupportedShaderLevel('),
        section(scripts, 'void __cdecl BSShaderManager_EnableShadows('),
        section(scripts, 'bool __cdecl BSShaderManager_GetShadows()'),
        section('src/fallout_shared/magic/effectitem.cpp', 'int __cdecl BSMAX_00647b70(int iA, int iB)'),
        section('src/staging/blk_004c0000_od.cpp', 'void __cdecl BSShaderManager_SetMaxShadowMaps('),
        section(manager, 'namespace ShadowAccumulators'),
        section(manager, 'template <> inline NiPointer<BSShaderAccumulator>::NiPointer()', end='}'),
        section(manager, 'template <> inline NiPointer<BSShaderAccumulator>& NiPointer<BSShaderAccumulator>::operator='),
        section(light, 'template<class T> inline NiPointer<T>::NiPointer()', end='}'),
        section(light, 'template<class T> inline NiPointer<T>::~NiPointer()'),
        section(light, 'template<class T> inline NiPointer<T>& NiPointer<T>::operator=(T* pkNew)'),
        section(light, 'void BSShaderAccumulator::SetShadowLight('),
        section(manager, 'static void CreateShadowAccumulators()'),
        section(manager, 'static void ReleaseShadowAccumulators()'),
        section(pool, 'BSShaderAccumulator* __cdecl BSShaderManager_GetNextAvailableShadowMapAccumulator()'),
        section(pool, 'void __cdecl BSShaderManager_ResetNextAvailableShadowMapAccumulator()'),
    ))


def run():
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shadow-slots-') as tmp:
        out = Path(tmp)
        (out / 'shadow_slots.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'shadow_slots.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/W4', '/UNDEBUG', '/EHsc', '/std:c++17',
            '/I' + str(out), '/I' + str(ROOT / 'include'), '/I' + str(ROOT / 'src/bsshader'),
            str(ROOT / 'tools/x64/shadow_accumulators_smoke.cpp'), '/Fe:' + str(exe),
            '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected Win32 shadow slot regression')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)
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
