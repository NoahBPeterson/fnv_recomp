#!/usr/bin/env python3
"""Exercise the Win32 shader-side matrix uploads and optional compiled vtable checks."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import NO_LIGHTING, section
from x64_frontier import I386, Object
from x64_sources import prepare_selected_tree

S = 'src/bsshader/'
LIGHTING, SHADOW, DECAL = [S + name + '.cpp' for name in ('lighting30shader', 'shadowlightshader', 'geometrydecalshader')]
OVERRIDES = {NO_LIGHTING: 'BSShaderNoLighting', LIGHTING: 'Lighting30Shader', DECAL: 'GeometryDecalShader'}


def check_tables(folder):
    for file, owner in OVERRIDES.items():
        path, = folder.glob('*-' + Path(file).stem + '.obj')
        obj = Object(path)
        if obj.machine != I386:
            raise ValueError(f'Not Win32: {path}')
        table, = [s for s in obj.symbols if s and s.name == '??_7' + owner + '@@6B@' and s.section > 0]
        slots = {offset - table.value: t.name for offset, t in obj.references(table.section)}
        if not slots.get(25 * 4, '').startswith('?SetupTransformationsAlt@' + owner + '@@'):
            raise AssertionError(f'Wrong slot 25 in {path}')
    print('PASS Win32 slot 25: no-lighting, lighting 3.0 and decal')


def fixture():
    return '\n'.join((
        section(S + 'bsshadernolighting_local.h', 'class BSShaderNoLighting : public BSShader', end='\n};'),
        section(DECAL, 'class PassReference', end='\n};'),
        section(DECAL, 'class GeometryDecalShader : public BSShader', end='\n};'),
        section(SHADOW, 'static bool ShadowConstantEnabled('),
        section(SHADOW, 'inline NiShaderConstantMapEntry* GetConstantMapEntry('),
        section(LIGHTING, 'static NiShaderConstantMapEntry* FindLightingEntry('),
        *(section(file, 'unsigned int ' + cls + '::SetupTransformationsAlt(') for file, cls in OVERRIDES.items()),
        section(SHADOW, 'unsigned int ShadowLightShader::SetupBoneMatrices('),
    ))


def run():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--objects', type=Path, help='Win32 shader object folder to verify')
    opts = parser.parse_args()
    if opts.objects:
        check_tables(opts.objects)
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-skin-bind-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [*OVERRIDES, SHADOW], 'x86')
        (out / 'skin_binding_bodies.inl').write_text(fixture(), encoding='latin1')
        for opt in ('Od', 'O2'):
            exe = out / ('skin_binding_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17',
                '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
                '/I' + str(ROOT / 'tools/x64'), str(ROOT / 'tools/x64/skin_binding_smoke.cpp'),
                '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
            ], cwd=out, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 binding test')
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
