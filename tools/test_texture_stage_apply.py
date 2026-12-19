#!/usr/bin/env python3
"""Exercise the Win32 texture stage and native state cache with a recording D3D device."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_stage_state import fixture as stage_group
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-texture-stage-apply-test'
UNIT = 'src/gamebryo2.2/corelibs/niconsolerenderer/nid3dpass.cpp'
CAPS = 'src/gamebryo2.2/corelibs/niconsolerenderer/niconsolerenderer.cpp'


def fixture():
    source = port_source((ROOT / UNIT).read_text(encoding='latin1'), UNIT, 'x86')
    caps = port_source((ROOT / CAPS).read_text(encoding='latin1'), CAPS, 'x86')
    tables = caps.index('bool DAT_0126f0d1 = 0;')
    initialize = caps.index('void BSStageState::InitializeSamplers(', tables)

    def body(signature):
        marker = '\n' + signature
        if source.count(marker) != 1:
            raise RuntimeError(f'Expected one {signature} in {UNIT}')
        start = source.index(marker) + 1
        return source[start:source.index('\n}', start) + 2]

    # Production Apply currently always returns success. A separate build
    # substitutes only this boundary to exercise the caller's failure path.
    group, apply = stage_group().split('int BeamTextureState::Apply(')
    return '\n'.join((
        group, '#ifndef INJECT_GROUP_FAILURE', 'int BeamTextureState::Apply(' + apply, '#endif',
        caps[tables:caps.index('\n}', initialize) + 2],
        body('void NiD3DTextureStage_SetD3DRenderer('),
        body('void BeamStage::ApplyPairToState('),
        body('void BeamStage::NiD3DTextureStage_SetFilterMode('),
        body('void BSStageState::SetGroupStage('),
        body('void BSStageState::SetGroupSampler('),
        body('bool BeamTextureState::GetSlotValue('),
        body('unsigned int BeamStage::GetTexCoordIndex('),
        body('bool __stdcall NiD3DTextureStage_CalculateTransformationMatrix(int mode, float* m)'),
        body('void BeamStage::SendDeviceCommands('),
        body('void BeamStage::BindTexture('),
        body('void BeamStage::ApplyPassState('),
        body('bool BeamStage::ApplyRenderStateChanges('),
    ))


def run():
    cl, env = find_msvc('x86')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'texture_stage_apply.inl').write_text(fixture(), encoding='latin1')
    for mode in ('normal', 'failure'):
        image = OUT / f'texture-stage-{mode}.exe'
        compiled = subprocess.run([
            cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
            *(['/DINJECT_GROUP_FAILURE'] if mode == 'failure' else []),
            '/I' + str(OUT), '/I' + str(ROOT / 'include'),
            str(ROOT / 'tools/x64/texture_stage_apply_smoke.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=OUT, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
           text=True, errors='replace')
        log = image.with_suffix('.log')
        log.write_text(compiled.stdout, encoding='utf8')
        if compiled.returncode:
            print(compiled.stdout)
            compiled.check_returncode()
        # Keep the full build log; summarize repeated double-to-float warnings
        # from the original transform arithmetic instead of hiding them.
        narrows = 0
        for line in compiled.stdout.splitlines():
            if 'warning C4244' in line and "'double' to 'float'" in line:
                narrows += 1
            else:
                print(line)
        if narrows:
            print(f'{narrows} double-to-float warnings in {log}', flush=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 test image')
        subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
