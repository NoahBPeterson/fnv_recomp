#!/usr/bin/env python3
"""Run the actual Win32 texture-stage tables and slot methods with a recording device."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-stage-state-test'
UNIT = 'src/staging/blk_00e80000_o2.cpp'


def fixture():
    source = port_source((ROOT / UNIT).read_text(encoding='latin1'), UNIT, 'x86')
    if '"State slot count"' not in source:
        raise RuntimeError('Missing native stage/sampler slot count check')

    def section(marker, last=None):
        if source.count(marker) != 1:
            raise RuntimeError(f'Expected one {marker} in {UNIT}')
        start = source.index(marker)
        end = source.index('\n}', source.index(last, start) if last else start)
        return source[start:end + 2]

    return '\n'.join([
        section('unsigned short DAT_0126f92c[14];', 'void InitializeTables()'),
        section('void BeamTextureState::ClearStageStates()'),
        section('void BeamTextureState::ClearSamplerStates()'),
        section('void BeamTextureState::SetStageValue(', 'int BeamTextureState::Apply('),
    ])


def run():
    cl, env = find_msvc('x86')
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'stage_state_bodies.inl').write_text(fixture(), encoding='latin1')
    image = OUT / 'stage-state.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/O2', '/W4',
        '/I' + str(OUT), '/I' + str(ROOT / 'include'),
        str(ROOT / 'tools/x64/stage_state_smoke.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 stage-state test executable')
    subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
