#!/usr/bin/env python3
"""Test the Win32 declaration and program lifecycle against built shader tables."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import RENDERER, section, native
from x64_frontier import I386, Object


def check_tables(folder):
    checked = set()
    consumers = 0
    for path in folder.glob('*.obj'):
        obj = Object(path)
        if obj.machine != I386:
            raise ValueError(f'Not Win32: {path}')
        for table in obj.symbols:
            if not table or table.section <= 0 or table.storage != 2 or not table.name.startswith('??_7'):
                continue
            slots = {offset - table.value: t.name for offset, t in obj.references(table.section)}
            if not slots.get(4 * 49, '').startswith('?HandleResetDevice@NiD3DShaderInterface@@'):
                continue
            base = table.name == '??_7NiD3DShaderInterface@@6B@'
            owner = 'NiD3DShaderInterface' if base else 'NiD3DShader'
            for i, member in ((47, 'SelectVertexDeclaration'), (48, 'UseShaderDeclaration'), (51, 'UnloadShader')):
                name = slots.get(4 * i, '')
                if not name.startswith(f'?{member}@{owner}@@'):
                    raise AssertionError(f'{path.name} {table.name} slot {i}: {name}')
            for i, member in ((49, 'HandleResetDevice'), (50, 'HandleLostDevice')):
                if slots.get(4 * i) != f'?{member}@NiD3DShaderInterface@@UAEXXZ':
                    raise AssertionError(f'Wrong argument count for {table.name} slot {i}')
            for i, member in enumerate(('IsShaderAvailable', 'CanRenderGeometry', 'IsShaderSupported',
                                        'IsShaderValid', 'IsShaderEnabled', 'SetIsBest'), 53):
                cls = owner if i < 57 else 'NiD3DShaderInterface'
                signature = 'UAEX_N@Z' if i == 58 else 'UAE_NXZ'
                if slots.get(4 * i) != f'?{member}@{cls}@@{signature}':
                    raise AssertionError(f'{path.name} {table.name} slot {i}: {slots.get(4 * i)}')
            consumers += 1
            checked.add(table.name)
    for owner in ('NiD3DShaderInterface', 'NiD3DShader', 'GeometryDecalShader', 'Lighting30Shader', 'BSShaderNoLighting'):
        if '??_7' + owner + '@@6B@' not in checked:
            raise AssertionError('No table checked for ' + owner)
    print(f'PASS Win32 shader slots 47-51 and 53-58: {consumers} emitted tables ({len(checked)} distinct)')


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('build', type=Path, help='Win32 build directory with shader objects and native headers')
    build = parser.parse_args().build.resolve()
    check_tables(build / 'obj')
    headers = build / 'sources/include'
    for name in ('NiD3DShader.h', 'NiD3DShaderInterface.h', 'NiD3DShaderState.inl', 'NiD3DPass.h'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale Win32 shader input: {name}')
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-shader-state-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        body = '\n'.join((
            section('tools/x64/fnv_native_nirefobject.inl', 'void NiRefObject::IncRefCount()'),
            section('tools/x64/fnv_native_nirefobject.inl', 'void NiRefObject::DecRefCount()'),
            section(RENDERER + 'niconsolefragmentshader.cpp', 'void __fastcall NiDX9FragmentShader_DestroyRendererData('),
        ))
        (out / 'shader_state_bodies.inl').write_text(body, encoding='latin1')
        for opt in ('Od', 'O2'):
            image = out / ('shader_state_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/Zc:sizedDealloc-',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + temp, '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_state_smoke.cpp'), '/Fe:' + str(image),
                '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=out, env=env, check=True)
            if not is_native_image(image, 'x86'):
                raise RuntimeError('Not Win32')
            subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
