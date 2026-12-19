#!/usr/bin/env python3
"""Win32 CPU test of the projected shadow references and stage selectors."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import compile_support, is_native_image
from test_audio_core import selected_bodies
from x64_sources import prepare_selected_tree


PARTS = {
    'include/NiPointer.h': ('template <class T> inline NiPointer<T>::NiPointer()',
                            'template <class T> inline NiPointer<T>::~NiPointer()'),
    'src/bsshader/bsshadermanager_nogf_variant.cpp': (
        '__forceinline void ReleaseReference(',
        'template <class T> __forceinline NiPointer<T>& NiPointer<T>::operator=(T* p)'),
    'src/staging/blk_00b60000_o2.cpp': (
        'void __stdcall ShadowLightShader_SetProjectedShadowMap(',
        'void __stdcall ShadowLightShader_SetProjectedShadowMaskMap(',
        'void __stdcall ShadowLightShader_SetProjectedShadowMapsForPass('),
    'src/staging/blk_00bc0000_o2.cpp': (
        'void S_00bcc590_Foo::ParallaxShader_SetupStaticTextures(',
        'void ShaderPassSetup_bce800::SkinShader_SetupStaticTextures('),
    'src/bsshader/tallgrassshader.cpp': ('void __stdcall TallGrassShader_SetupPassTextures(',),
}


def run(sources, out):
    cl, env = find_msvc('x86')
    (out / 'shadow_bodies.inl').write_text(selected_bodies(sources, PARTS), encoding='latin1')
    obj = compile_support(cl, env, out, 'projected_shadows_smoke',
                          (out, sources / 'include', sources / 'src/bsshader'),
                          cxx=True, options=('/std:c++17',))
    image = out / 'projected-shadows.exe'
    subprocess.run([str(Path(cl).with_name('link.exe')), '/NOLOGO', '/MACHINE:X86',
                    '/INCREMENTAL:NO', '/OUT:' + str(image), str(obj)], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 projected-shadows test')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=10)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sources', type=Path, help='Use a generated native Win32 tree')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-projected-') as temp:
        out = Path(temp)
        if not args.sources:
            prepare_selected_tree(ROOT, out, PARTS, 'x86')
        run((args.sources or out).resolve(), out)
