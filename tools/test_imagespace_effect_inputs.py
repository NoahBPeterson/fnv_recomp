#!/usr/bin/env python3
"""Check the Win32 pass-graph code in isolation from a graphics device."""

import hashlib
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native as native_source, section
from x64_sources import prepare_selected_tree


OUT = ROOT / 'out/win32-dec14-imagespace-input-test'
UNIT = 'src/bsshader/imagespaceeffect.cpp'
TEXTURE = 'src/bsshader/imagespacetexture_o2_variant.cpp'


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'sources'
    prepare_selected_tree(ROOT, sources, [UNIT, TEXTURE, 'src/bsshader/imagespaceshaderparam.cpp'], 'x86')
    for path, guard in (('include/ImageSpaceEffect.h', '"PC effect size"'), (UNIT, '"PC texture filter"')):
        if guard not in (sources / path).read_text(encoding='latin1'):
            raise RuntimeError(f'Missing layout check in generated {path}: {guard}')
    single_input = section('src/bsshader/imagespaceeffectnoise.cpp', 'void ImageSpaceEffect::SetEffectParamAt(')
    (sources / 'src/bsshader/effect_one_input.inl').write_text(single_input + '\n', encoding='latin1')
    refs = section('src/bsshader/bsshaderpplightingproperty.cpp', 'inline void NiTexture::IncRefCount()',
                   'inline void NiTexture::DecRefCount()', end=' }')
    texture = refs + '\n' + section(TEXTURE, 'BSRenderedTexture* ImageSpaceTexture::GetRenderedTexture() const',
                      'ImageSpaceTexture* ImageSpaceTexture::InitializeFields_00ba3940(')
    param = 'src/bsshader/imagespaceshaderparam.cpp'
    start, marker, _ = native_source(param).partition('// Releases and reallocates the vertex and pixel constant arrays,')
    if not marker or 'ImageSpaceShaderParam::~ImageSpaceShaderParam()' not in start:
        raise RuntimeError('Missing production shader parameter lifetime')
    lifetime = sources / 'src/bsshader/test_shader_params.cpp'
    lifetime.write_text('\n'.join((start,
        section('src/bsshader/imagespaceeffectparam.h', 'NiColorA::NiColorA(float fR,'),
        section(param, 'void ImageSpaceShaderParam::ClearConstantGroups('),
        section(param, 'void ImageSpaceShaderParam::SetShaderConstantVector4(int index, float x,'),
    )), encoding='latin1')
    texture += '\n' + section(TEXTURE, 'void ImageSpaceTexture::ImageSpaceTexture_ReturnRenderedTexture()',
                              'ImageSpaceTexture::~ImageSpaceTexture()')
    water = '\n'.join((
        section('src/staging/blk_00ba0000_o2.cpp', 'struct BBA13D0CurvePoint', 'float __cdecl randnormal('),
        section(TEXTURE, 'namespace WaterFFT'),
        section('src/unmapped/sincos.cpp', 'float __stdcall ImageSpaceEffectWaterFFT_Phillips('),
        section('src/unmapped/sincos.cpp', 'inline float LocalSin(', 'void ImageSpaceEffectWaterFFT::AllocateStorage('),
        section(TEXTURE, 'void ImageSpaceEffectWaterFFT::InitializeUtilityBuffers()',
                'void ImageSpaceEffectWaterFFT::Render('),
    ))
    (sources / 'src/bsshader/water_passes.inl').write_text(water + '\n', encoding='latin1')
    (sources / 'src/bsshader/texture_slots.inl').write_text(texture + '\n', encoding='latin1')
    native = ROOT / 'tools/x64'
    for opt in ('Od', 'O2'):
        image = OUT / f'imagespace-inputs-{opt}.exe'
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/' + opt, '/EHsc', '/MT', '/Zc:sizedDealloc-',
            '/FI' + str(sources / 'include/fnv_x64.h'),
            '/I' + str(sources / 'include'), '/I' + str(sources / 'src/bsshader'),
            '/I' + str(native), str(native / 'imagespace_effect_inputs_smoke.cpp'), str(lifetime),
            str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], env=env, cwd=OUT, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 image-space inputs test')
        subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)
        # PC 011ADA20 and an independent lower_bound oracle for BA13D0,
        # narrowing to float at the x87 stores, for all 32768 CRT outputs.
        for name, digest in (
            ('curve.bin', 'd0240e73ee5771afa707bc71d6836e875d96b29067de2c5dcbfe965717858921'),
            ('samples.bin', '771b5e8b53a8fecd667e08bc56ec451e38e688d1be5d6512a8d0e8fdcf5def26'),
        ):
            if hashlib.sha256((OUT / name).read_bytes()).hexdigest() != digest:
                raise RuntimeError(f'{opt} water sampler mismatch in {name}')
        print(f'Win32 {opt}: all 32768 PC water samples and curve bytes matched')


if __name__ == '__main__':
    run()
