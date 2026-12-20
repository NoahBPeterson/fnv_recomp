#!/usr/bin/env python3
"""Exercise image-space reloads and pass selection against recording compiler and pass sinks."""

import re
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, prepare_headers, section


def fixture():
    water = 'src/bsshader/watershader.cpp'
    src = 'src/staging/blk_00b80000_o2.cpp'
    names = re.findall(r'^class (ImageSpaceShader\w+) : public ImageSpaceShader(?:Noise|FFTWrap|FFTWrapLast|Wading)?$', native(src), re.M)
    assert len(set(names)) == len(names) == 28
    parts = [
        section(src, 'template<class T> inline NiPointer<T>::NiPointer()', end='{}'),
        section(src, 'template<class T> inline NiPointer<T>::~NiPointer()'),
        section(src, 'template<class T> inline NiPointer<T>& NiPointer<T>::operator=(T* pkNew)'),
        section('src/gamebryo2.2/corelibs/niconsolerenderer/nid3dgpuprogramcache.cpp',
                'const char* NiD3DGPUProgramCache::GetPixelShaderProfile('),
        section(src, 'void ImageSpaceShader::LoadShaders('),
        section('include/ImageSpaceShader.h', 'class ImageSpaceShaderNoise :', 'class ImageSpaceShaderWading :', end='\n};'),
        section(src, 'namespace ImageSpacePassState'),
        section(src, 'void ImageSpaceShader::SetRenderPass('),
        section(src, 'bool ImageSpaceShader::BuildPass('),
        section(src, 'bool ImageSpaceShader::SetupPasses()'),
        section(src, 'bool ImageSpaceShaderNoise::SetupPasses()'),
        section(src, 'bool ImageSpaceShaderFFTWrap::SetupPasses()'),
        section(src, 'bool ImageSpaceShaderFFTWrapLast::SetupPasses()'),
        section(src, 'void ImageSpaceShader::SetPassStates()'),
        section(src, 'void ImageSpaceShaderWading::SetPassStates()'),
        section(water, 'struct WaterVec4', end='\n};'),
        section(water, 'namespace WaterPassState'),
        section(water, 'unsigned int WaterPassState::pixelMasks[74]', end=';'),
        section(water, 'static bool WaterPassIndex('),
        section(water, 'void WaterShader::SetRenderPass('),
        section(water, 'void __cdecl UpdateWaterInputs('),
        section(water, 'void WaterShader::Func_63('),
        section(water, 'void WaterShader::ClearAllTextureStages('),
        section(water, 'void WaterShader::ReleaseProgramsAndPasses('),
        section(water, 'bool WaterShader::Initialize('),
        section(water, 'WaterShader::~WaterShader()'),
        section(water, 'struct WaterShaderDesc', end='\n};'),
        section(water, 'struct WaterShaderScratch', end='\n};'),
        section(water, 'static void InitWaterVertex('),
        section(water, 'void WaterShader::LoadShaders()'),
        section(water, 'void WaterShader::Reinitialize()'),
    ]
    for name in names:
        parts.append(section(src, 'class ' + name + ' : public ImageSpaceShader', end='\n};'))
        parts.append(section(src, 'void ' + name + '::Reinitialize()'))
    for name in ('ImageSpaceShaderStencilCopy', 'ImageSpaceShaderStencilCopyNoTextureNoDepth'):
        parts.append(section(src, 'void ' + name + '::SetPassStates()'))
    return '\n'.join(parts)


def run():
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-image-programs-') as tmp:
        out = Path(tmp)
        env.update(TMP=tmp, TEMP=tmp)
        runtime = ROOT / 'tools/x64'
        prepare_headers(out, runtime, 'image_programs_smoke.cpp')
        (out / 'image_programs.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'image_programs.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/EHsc', '/std:c++17', '/UNDEBUG', '/Gy',
            '/I' + tmp, '/I' + str(runtime),
            str(runtime / 'image_programs_smoke.cpp'), str(runtime / 'fnv_native_allocator.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 image program fixture')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
