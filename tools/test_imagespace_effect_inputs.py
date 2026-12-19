#!/usr/bin/env python3
"""Check the Win32 pass-graph code in isolation from a graphics device."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from x64_sources import prepare_selected_tree


OUT = ROOT / 'out/win32-dec14-imagespace-input-test'
UNIT = 'src/bsshader/imagespaceeffect.cpp'


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'sources'
    prepare_selected_tree(ROOT, sources, [UNIT], 'x86')
    for path, guard in (('include/ImageSpaceEffect.h', '"PC effect size"'), (UNIT, '"PC texture filter"')):
        if guard not in (sources / path).read_text(encoding='latin1'):
            raise RuntimeError(f'Missing layout check in generated {path}: {guard}')
    native = ROOT / 'tools/x64'
    image = OUT / 'imagespace-inputs.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/O2', '/EHsc', '/MT', '/Zc:sizedDealloc-',
        '/I' + str(sources / 'include'), '/I' + str(sources / 'src/bsshader'),
        str(native / 'imagespace_effect_inputs_smoke.cpp'),
        str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], env=env, cwd=OUT, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 image-space inputs test')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
