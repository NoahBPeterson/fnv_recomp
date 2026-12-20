#!/usr/bin/env python3
"""Run the Win32 shadow texture-effect pass with a recording D3D device."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import program_setters
from test_stage_state import fixture as stage_group
from x64_sources import port_source


OUT = ROOT / 'out/win32-shadow-texture-effect-test'
SHADOW = 'src/staging/blk_00b60000_o2.cpp'
RENDERER = 'src/gamebryo2.2/corelibs/niconsolerenderer/'


def fixture():
    def native(path):
        return port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86')

    def body(source, signature):
        start = '\n' + signature
        if source.count(start) != 1:
            raise RuntimeError(f'Expected one {signature}')
        pos = source.index(start) + 1
        return source[pos:source.index('\n}', pos) + 2]

    shadow = native(SHADOW)
    shader = native('src/bsshader/shadowlightshader.cpp')
    for check in ('fits', 'effectVectorSize', 'propertyFlagsOffset', 'effectDataOffset', 'passKeyOffset'):
        if 'static_assert(' + check not in shadow:
            raise RuntimeError(f'Lost Win32 texture-effect assertion: {check}')
    bridges = (ROOT / 'tools/x64/fnv_native_dx9_renderer.inl').read_text(encoding='latin1')
    return '\n'.join((
        'namespace FnvStartup {',
        body(bridges, 'void SetRenderState(DX9RenderState*'),
        body(bridges, 'void SetBlend(DX9RenderState*'),
        '}',
        stage_group(),
        body(native(RENDERER + 'niconsolerenderer.cpp'), 'void BSStageState::InitializeSamplers('),
        body(native(RENDERER + 'nid3dpass.cpp'), 'void BeamStage::ApplyPairToState('),
        body(native(RENDERER + 'nid3dpass.cpp'), 'NiTexture* __stdcall BSShaderTextures::GetNormalMap('),
        body(shadow, 'static __forceinline void SetShaderVector('),
        body(shadow, 'using ShadowEffectData = '),
        body(shadow, 'void __stdcall UpdateLightAndFogGlobals('),
        body(shadow, 'void BSBatchPass::SetupTextureEffect('),
        'namespace BSBatchPass {',
        shader[shader.index('NiPointer<NiD3DPixelShader> shadowPixelShaders['):
               shader.index('// PC 0x00fb9bc0')],
        '}',
        shader[shader.index('struct ShaderEntry\n{'):
               shader.index('inline void NiD3DPixelShader::IncRefCount()')],
        shader[shader.index('struct ShaderCompiler : BSShader'):
               shader.index('// @fnv 0x00b74210')],
        body(shader, 'void ShaderCompiler::ShadowLightShader_LoadPixelShaders()'),
        body(shader, 'inline unsigned int NiD3DPass::GetStageCount()'),
        program_setters(),
        body(shader, 'void __cdecl ShadowLightShader_PresetTextureEffectPasses_2x()\n{'),
    ))


def run():
    cl, env = find_msvc('x86')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'shadow_texture_effect.inl').write_text(fixture(), encoding='latin1')
    image = OUT / 'shadow-texture-effect.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
        '/I' + str(OUT), '/I' + str(ROOT / 'include'), '/I' + str(ROOT / 'src/bsshader'),
        str(ROOT / 'tools/x64/shadow_texture_effect_smoke.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 shadow texture-effect test executable')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
