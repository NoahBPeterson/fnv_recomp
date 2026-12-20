#!/usr/bin/env python3
"""Check Win32 global shader constant registration and release with the game allocator."""

import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native
from x64_frontier import Object


def check_slots():
    obj = Object(BUILD / 'obj/NiShaderFactoryBase.obj')
    table, = [s for s in obj.symbols if s and s.name == '??_7NiShaderFactory@@6B@']
    slots = {offset - table.value: target.name.split('@')[0]
             for offset, target in obj.references(table.section) if offset >= table.value}
    # Scalar or vector deleting destructor per MSVC codegen; same object slot.
    if slots.get(0) not in ('??_ENiShaderFactory', '??_GNiShaderFactory'):
        raise RuntimeError(f'Unexpected factory destructor: {slots.get(0)}')
    expected = [slots[0], '?DeleteThis', '?RetrieveShader', '?FindShader', '?ReleaseShader',
                '?ReleaseShaderByName', '?InsertShader', '?RemoveShader', '?RemoveAllShaders',
                '?IsDefaultShader', '?InsertLibrary', '?FindLibrary', '?RemoveLibrary',
                '?RemoveAllLibraries', '?GetFirstLibrary', '?GetNextLibrary'] + ['__purecall'] * 12
    if slots != {4 * i: s for i, s in enumerate(expected)}:
        raise RuntimeError(f'Win32 shader factory slots differ from 010A2164: {slots}')
    print('Verified all 28 NiShaderFactory slots.')


def run():
    check_slots()
    headers = BUILD / 'sources/include'
    for name in ('NiShaderFactory.h', 'NiGlobalConstantEntry.h', 'NiGlobalConstantEntry.inl',
                 'NiShaderConstantRelease.h', 'NiGlobalConstantMap.inl', 'NiShaderFactoryState.inl',
                 'NiShaderFactoryBase.inl'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale factory provider header: {name}')
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-entry-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('entry_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_global_entry_smoke.cpp'),
                str(BUILD / 'NiGlobalConstantMap.lib'), str(BUILD / 'NiStrings.lib'),
                str(BUILD / 'NiMemObject.lib'), str(BUILD / 'NiRefObject.lib'),
                str(BUILD / 'NiGlobalConstantEntry.lib'), str(BUILD / 'NiShaderFactoryState.lib'),
                str(BUILD / 'NiShaderFactoryBase.lib'),
                '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader constant entry test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
