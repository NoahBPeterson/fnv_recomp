"""Exercise world startup settings from a selected native build, without a game install."""

import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, TARGETS, find_msvc, is_native_coff


def startup_bodies(tree):
    # The complete translation units still depend on unrelated game services.
    # Use the generated bodies and data, with the game's compiled setting registry.
    def read(path):
        return (tree / path).read_text(encoding='latin1')

    def body(source, signature):
        start = source.index('\n' + signature) + 1
        return source[start:source.index('\n}', start) + 2]

    fade = read('src/bsshader/bsfadenode.cpp')
    yield fade[fade.index('unsigned char DAT_011ad7b4 ='):fade.index('// LocalPt3:')]
    physics = read('include/fnv_native_physics_batch.inl')
    yield next(line for line in physics.splitlines() if line.startswith('int DAT_011afe5c ='))
    yield body(read('src/staging/blk_00c60000_o2.cpp'), 'void __cdecl bhkWorldCinfo_SetSimulationType(')
    havok = read('src/staging/blk_00620000_od.cpp')
    yield body(havok, 'static inline void ApplyHavokSimulationSetting(')
    yield body(havok, 'static inline void CopyHavokSourcePrefix(')
    yield next(line for line in physics.splitlines() if line.startswith('float DAT_012677bc ='))
    setters = read('src/staging/blk_00440000_od.cpp')
    for name in ('DAT_011b0128', 'DAT_011b0150', 'bhkCharacterController_fMinHurtfulMass'):
        yield next(line for line in setters.splitlines() if line.startswith('float ' + name + ' ='))
    for name in ('bhkWorld_SetDebrisMaxVelocity', 'bhkWorld_SetDebrisMinExtent',
                 'bhkCharacterController_SetMultipleStepSpeed', 'bhkCharacterController_SetMinHurtfulMass',
                 'bhkCharacterListener_SetMoveLimitMass', 'TES_InitFadeOutMultipliers',
                 'BSFadeNode_SetFadeInTime', 'BSFadeNode_SetFadeOutTime', 'BSFadeNode_SetFadeInThreshold',
                 'BSFadeNode_SetFadeOutThreshold', 'BSFadeNode_SetDistanceMultiplier'):
        yield body(setters, 'void ' + name + '(')
    player = read('src/fallout/ai/playercharacter.cpp')
    yield next(line for line in player.splitlines() if line.startswith('unsigned int DAT_011c3c00 ='))
    yield body(player, 'static inline void TrackWorldGridArea(')
    yield body(player, 'static inline void ApplyWorldDebrisSettings(')
    yield body(player, 'static inline void ApplyWorldControllerSettings(')
    menu = read('src/fallout/interface/menus/startmenu.cpp')
    yield body(menu, 'float BSFadeNode_GetFadeOutMultiplier(')
    yield body(menu, 'void SetFloatAt(')
    yield body(read('src/staging/blk_004e0000_od.cpp'), 'void BSFadeNode_SetFadeEnabled(')
    yield body(read('src/fallout_shared/tesobjectcell.cpp'), 'unsigned char BSFadeNode_GetFadeEnabled(')
    main = read('src/fallout/misc/main.cpp')
    for kind in ('Actor', 'Item', 'Object'):
        yield body(main, 'void BSFadeNode_SetLODFadeOut' + kind + 'Mult(')
    world = read('include/fnv_native_tes_world.inl')
    start = world.index('    bhkCharacterListener_SetMoveLimitMass(')
    end = world.index('    MessageHandler_SetWarningQueueing(', start)
    yield 'void ApplyControllerAndFadeSettings()\n{\n' + world[start:end] + '}'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--build', type=Path, required=True)
    build = parser.parse_args().build.resolve()
    report = json.loads((build / 'report.json').read_bytes())
    arch = next(a for a, target in TARGETS.items() if target == report['target'])
    required = {'src/bsmain/setting_h_unit.cpp', 'src/generated/setting_float_initializers.cpp'}
    objects = {r['source']: Path(r['object']) for r in report['results']
               if r['source'] in required and not r['error'] and r.get('object')}
    if objects.keys() != required or not all(is_native_coff(p, arch) for p in objects.values()):
        parser.error('the build must include the native settings and float initializer objects')
    cl, env = find_msvc(arch)
    with TemporaryDirectory(prefix='fnv-world-settings-') as scratch:
        out = Path(scratch)
        tree = build / 'sources'
        (out / 'world_settings_bodies.inl').write_text('\n'.join(startup_bodies(tree)), encoding='latin1')
        subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/I' + str(tree / 'include'),
                        '/I' + str(out), str(ROOT / 'tools/x64/world_settings_smoke.cpp'),
                        str(ROOT / 'tools/x64/fnv_native_allocator.cpp'),
                        *map(str, objects.values()), '/Fe:world.exe', '/link', '/MACHINE:' + arch,
                        'advapi32.lib'], cwd=out, env=env, check=True)
        subprocess.run([str(out / 'world.exe')], cwd=out, env=env, check=True, timeout=30)


if __name__ == '__main__':
    main()
