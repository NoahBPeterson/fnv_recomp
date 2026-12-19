#!/usr/bin/env python3
"""Check Win32 BSShader cache and BSCore random draws without starting Direct3D."""

import json
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

from build_native_modules import MODULE_BUILD, MODULES, probe
from build_x64 import ROOT, compile_unit, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_frontier import Object
from x64_sources import prepare_selected_tree


# Independent of the C++ switch: PC jump table at 00b55748, one-based.
FACTORIES = {
    1: 'ShadowLight', 2: 'TallGrass', 3: 'DistantLOD', 4: 'SpeedTreeBranch',
    5: 'SpeedTreeFrond', 6: 'SpeedTreeLeaf', 7: 'BloodSplatter', 8: 'DistantTree',
    9: 'Debug', 10: 'Sky', 13: 'Hair', 14: 'Skin', 15: 'Parallax', 16: 'GeometryDecal',
    17: 'Water', 24: 'Particle', 25: 'Bolt', 26: 'Beam', 29: 'Lighting30',
    30: 'Precipitation', 32: 'Tile', 33: 'NoLighting', 34: 'VolumetricFog',
}


def fixture(sources):
    # Exercise the real dispatch, cache lifetime and particle arithmetic.
    # Substitute only the GPU boundary; check the compiled providers separately.
    folder = sources / 'src/bsshader'
    manager = (folder / 'bsshadermanager.cpp').read_text(encoding='latin1')
    textures = (folder / 'bsshadermanager_nogf_variant.cpp').read_text(encoding='latin1')
    particles = (folder / 'particleshaderproperty.cpp').read_text(encoding='latin1')
    start = manager.index('template <> inline NiPointer<NiShader>::NiPointer()')
    cache = manager[start:manager.index('class B4F9A0ShaderManager', start)]
    slots = re.findall(r'^NiPointer<NiTexture> DAT_011f95[^;]+;', textures, re.M)
    if sum(line.count('DAT_') for line in slots) != 15:
        raise ValueError('Shader texture layout changed')
    start = particles.index('struct Particle\n{')
    return '\n'.join([
        cache, *slots, particles[start:particles.index('\n};', start) + 3],
        'static constexpr unsigned occupied[] = {' + ', '.join(map(str, FACTORIES)) + '};',
        *(f'NiShader* BSShaderFactories::Create{name}() {{ return create({index}); }}'
          for index, name in FACTORIES.items()),
        selected_bodies(sources, {
            'src/bsshader/bsshadermanager.cpp': ('NiShader* BSShaderManager::GetShader(',),
            'src/bsshader/bsshaderaccumulator.cpp': ('void BSShaderManager_RenderDebugTexture()',),
            'src/bsshader/bsshadermanager_nogf_variant.cpp': ('void ReleaseShaderTextures()',),
            'src/bsshader/particleshaderproperty.cpp': (
                'inline float RandomRange(', 'void ParticleInitializer::InitParticles('),
        }),
    ])


def check_providers(cl, env, build, out):
    # Use the actual game recipe for the five factories in the mixed staging
    # unit. It is a separate link input, never a member of BSShader.lib.
    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    source = 'src/staging/blk_00bc0000_o2.cpp'
    (index, unit), = ((i, u) for i, u in enumerate(units, 1) if u['source'] == source)
    for directory in ('obj', 'logs'):
        (out / directory).mkdir()
    prepare_selected_tree(ROOT, out / 'sources', [source], 'x86')
    row = compile_unit(index, unit, cl, env, out, out / 'sources', False, 'x86')
    if row['error']:
        raise RuntimeError(Path(row['log']).read_text(errors='replace'))
    staging = Path(row['object'])
    manager, = (build / 'obj').glob('*-bsshadermanager.obj')
    obj = Object(manager)
    dispatch, = (s for s in obj.symbols if s and s.section > 0 and s.name.startswith('?GetShader@BSShaderManager@@'))
    calls = [s.name for _, s in obj.references(dispatch.section) if '@BSShaderFactories@@' in s.name]
    expected = {f'?Create{name}@BSShaderFactories@@YAPAVNiShader@@XZ' for name in FACTORIES.values()}
    if set(calls) != expected or len(calls) != len(expected):
        raise RuntimeError(f'Unexpected Win32 dispatch calls: {expected ^ set(calls)}')
    staged = {f['symbol'] for f in unit['functions']} & expected
    provided = {s.name for s in Object(staging).symbols if s and s.storage == 2 and s.section > 0}
    if len(staged) != 5 or provided & expected != staged:
        raise RuntimeError('Staged factory definitions differ from their Win32 address map')
    report = json.loads((build / 'module-link.json').read_bytes())
    baseline = report['probes']['+'.join(MODULES)]
    remaining = set(baseline['unresolved']) & expected
    if remaining != staged or set(baseline['duplicate_definitions']) & expected:
        raise RuntimeError(f'Incorrect factory ownership: {remaining ^ staged}')
    side = probe(cl, env, build, MODULES, extra_objects=[staging])
    errors = set(side['unresolved']) | set(side['duplicate_definitions'])
    if errors & expected:
        raise RuntimeError(f'Factory link errors: {errors & expected}')
    print('Win32 factory references: 18 local, 5 staged, all 23 resolved in side link', flush=True)


def run(build, out):
    sources = build / 'sources'
    cl, env = find_msvc('x86')
    check_providers(cl, env, build, out)
    (out / 'shader_bodies.inl').write_text(fixture(sources), encoding='latin1')
    image = out / 'shader.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-',
        '/I' + str(sources / 'include'), '/I' + str(sources / 'src/bscore'), '/I' + str(out),
        str(ROOT / 'tools/x64/shader_modules_smoke.cpp'),
        str(ROOT / 'tools/x64/fnv_native_allocator.cpp'),
        str(build / 'BSCore.lib'), str(build / 'BSMain.lib'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', 'advapi32.lib',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 shader test')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    with TemporaryDirectory(prefix='fnv-shader-modules-') as temp:
        run(MODULE_BUILD, Path(temp))
