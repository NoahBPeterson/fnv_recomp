#!/usr/bin/env python3
"""Win32 projected-shadow references and stage selection, without a game build or GPU.

Run: py -3 -B tools/test_projected_shadows.py
"""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import time

from build_x64 import ROOT, find_msvc
from link_x64 import compile_support, is_native_image
from test_audio_core import selected_bodies
from x64_frontier import Object
from x64_sources import port_source


MANAGER = 'src/bsshader/bsshadermanager_nogf_variant.cpp'
LIGHTING = 'src/staging/blk_00c00000_o2.cpp'
DYNAMIC = 'src/bsshader/bsdynamicshadow.h'
TALL_GRASS = 'src/bsshader/tallgrassshader.cpp'
STAGED = 'src/staging/blk_00bc0000_o2.cpp'
PARTS = {
    'src/gamebryo2.2/corelibs/niconsolerenderer/nid3dpass.cpp': (
        'NiTexture* __stdcall BSShaderTextures::GetNormalMap(',),
    'include/NiPointer.h': ('template <class T> inline NiPointer<T>::NiPointer()',
                            'template <class T> inline NiPointer<T>::~NiPointer()'),
    MANAGER: (
        '__forceinline void ReleaseReference(',
        'template <class T> __forceinline NiPointer<T>& NiPointer<T>::operator=(T* p)',
        'void ReleaseShaderTextures()'),
    'src/staging/blk_00b60000_o2.cpp': (
        'void __stdcall BSShaderTextures::SetNormalMap(',
        'void __stdcall ShadowLightShader_SetProjectedShadowMap(',
        'void __stdcall ShadowLightShader_SetProjectedShadowMaskMap(',
        'void __stdcall ShadowLightShader_SetProjectedShadowMapsForPass('),
    STAGED: (
        'void S_00bcc590_Foo::ParallaxShader_SetupStaticTextures(',
        'void ShaderPassSetup_bce800::SkinShader_SetupStaticTextures('),
    TALL_GRASS: ('void __stdcall TallGrassShader_SetupPassTextures(',),
}


def prepare_inputs(out):
    # Apply the same Win32 transformations as the game to just the sources
    # used by this CPU test. No full header refresh or shared build tree.
    for path in (*PARTS, LIGHTING, DYNAMIC, 'include/BSProjectedShadows.h',
                 'src/bsshader/bsprojectedshadows.inl', 'src/bsshader/bsnormalmap.h'):
        source = (ROOT / path).read_text(encoding='latin1')
        target = out / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(port_source(source, path, 'x86'), encoding='latin1')


def fixture(sources):
    manager = (sources / MANAGER).read_text(encoding='latin1')
    if manager.count('#include "bsprojectedshadows.inl"') != 1:
        raise ValueError('Expected the shader manager to own the projected textures')
    slots = [line for line in manager.splitlines() if line.startswith('NiPointer<NiTexture> DAT_011f95')]
    if sum(line.count('DAT_') for line in slots) != 15:
        raise ValueError('Unexpected default texture slots')
    return '\n'.join([
        *slots, selected_bodies(sources, PARTS), 'namespace Lighting30 {',
        selected_bodies(sources, {LIGHTING: ('void SetProjShadowMaps(NiD3DPass* pass)',)}), '}',
        'namespace BSBatchPass {',
        selected_bodies(sources, {DYNAMIC: (
            'inline NiRenderedTexture* BorrowShadowTexture(const NiPointer<NiRenderedTexture>&',
            'inline NiRenderedTexture* FirstLightShadowTexture()',
        )}), '}',
        'namespace fnv_00bac950 {',
        selected_bodies(sources, {TALL_GRASS: ('int Self::TallGrassShader_SetupGeometryTextures(',)}), '}',
        selected_bodies(sources, {STAGED: ('void SpeedTreeBranchShader::SetupTextures(',)}),
    ])


def run(sources, out):
    cl, env = find_msvc('x86')
    env.update(TMP=str(out), TEMP=str(out))
    (out / 'shadow_bodies.inl').write_text(fixture(sources), encoding='latin1')
    obj = compile_support(cl, env, out, 'projected_shadows_smoke',
                          (out, sources / 'include', sources / 'src/bsshader'),
                          cxx=True, options=('/std:c++17',))
    # Keep the externally named slots recorded at 011f95e4 and 011f95e8.
    expected = {f'?{name}@BSProjectedShadows@@3V?$NiPointer@VNiTexture@@@@A'
                for name in ('projectedShadow', 'projectedShadowMask')}
    names = {s.name for s in Object(obj).symbols if s and s.storage == 2 and s.section > 0}
    if expected - names:
        raise RuntimeError(f'Missing stable projected-shadow symbols: {expected - names}')
    image = out / 'projected-shadows.exe'
    subprocess.run([str(Path(cl).with_name('link.exe')), '/NOLOGO', '/MACHINE:X86',
                    '/INCREMENTAL:NO', '/OUT:' + str(image), str(obj)], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 projected-shadows test')
    try:
        subprocess.run([image], cwd=out, env=env, check=True, timeout=10)
    finally:
        # As in test_controls, Windows can briefly hold the exited image open.
        for attempt in range(21):
            try:
                image.unlink()
                break
            except PermissionError as error:
                if error.winerror != 32 or attempt == 20:
                    raise
                time.sleep(0.1)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sources', type=Path, help='Use a generated native Win32 tree')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-projected-') as temp:
        out = Path(temp)
        if not args.sources:
            prepare_inputs(out)
        run((args.sources or out).resolve(), out)
