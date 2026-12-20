#!/usr/bin/env python3
"""Run Win32 shadow presets against the PC traces without game files."""

import subprocess
import tempfile
from pathlib import Path

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import program_setters
from x64_sources import port_source


def fixture():
    path = 'src/bsshader/shadowlightshader.cpp'
    source = port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86')

    def body(signature):
        marker = '\n' + signature
        if source.count(marker) != 1:
            raise RuntimeError(f'Expected one {signature}')
        pos = source.index(marker) + 1
        return source[pos:source.index('\n}', pos) + 2]

    # Isolate only the cursor branch of UpdateLightPass, with the original
    # mode check and color writes. Its matrix/renderer paths are not invoked.
    lighting = body('void __stdcall UpdateLightPass(')
    if lighting.count('    if (id == 0x24b)') != 1:
        raise RuntimeError('Expected one 0x24b first-light branch')
    return '\n'.join((
        'namespace BSBatchPass {',
        source[source.index('NiPointer<NiD3DPixelShader> shadowPixelShaders['):
               source.index('static void ClearShadowPrograms()')],
        '}',
        body('inline unsigned int NiD3DPass::GetStageCount()'),
        body('inline void NiD3DPass::AppendStage('),
        program_setters(),
        body('void __cdecl ShadowLightShader_PresetAmbDiffTexPasses_1x()\n{'),
        body('void __cdecl ShadowLightShader_PresetADPasses_2x()\n{'),
        body('void __cdecl ShadowLightShader_PresetADTPasses_2x()\n{'),
        body('void __cdecl ShadowLightShader_PresetADTSPasses_2x()\n{'),
        body('void __cdecl ShadowLightShader_PresetLandscape_2x()\n{'),
        body('void __cdecl ShadowLightShader_PresetSpecularPasses_2x()\n{'),
        body('struct Quad119\n{') + ';',
        'static void LightBranch(BSShaderLightingProperty* pProperty, unsigned id, Quad119& diffuseColor)\n{',
        lighting[lighting.index('    if (id == 0x24b)'):],
    ))


def run():
    cl, env = find_msvc('x86')
    with tempfile.TemporaryDirectory(prefix='fnv-shadow-presets-') as temp:
        out = Path(temp)
        (out / 'shadow_presets.inl').write_text(fixture(), encoding='latin1')
        image = out / 'shadow-presets.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
            '/I' + temp, '/I' + str(ROOT / 'include'),
            str(ROOT / 'tools/x64/shadow_presets_smoke.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 shadow preset test executable')
        subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
