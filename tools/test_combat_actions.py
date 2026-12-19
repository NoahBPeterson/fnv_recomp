#!/usr/bin/env python3
"""Verify the two native action owners and exercise registration, not live AI."""
import argparse
import json
from pathlib import Path
import re
import struct
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc, is_native_coff
from x64_frontier import Object

BASE = 'src/fallout/ai/combat/'
SLOTS = ['CanExecute', 'ExecuteAction', 'IsActionValid', 'GetCost', 'DescribeAction']
# PC table addresses in COMBAT_ACTION order, not file or vtable order.
TABLES = (0x108cb94, 0x108cbac, 0x108cb50, 0x108cb7c, 0x108cbf4, 0x108cc0c, 0x108cc24,
          0x108cbc4, 0x108cbdc, 0x108cc3c, 0x108cc54, 0x108cc6c, 0x108cc84, 0x108cc9c,
          0x108ccb4, 0x108cccc, 0x108cce4, 0x108ccfc, 0x108cd14, 0x108cd2c, 0x108cd44,
          0x108cd5c, 0x108cd74, 0x108cd8c, 0x108cdbc, 0x108cdd4, 0x108cda4)
DEFAULTS = (0x979e90, 0x8d0600, 0x80f7d0, 0x979e40, 0x979e60)


def check_dispatch(paths, arch, types, expected):
    objects = [Object(paths[BASE + file + '.cpp']) for file in ('combataction', 'combatactions')]
    definitions = {sym.name: (obj, sym) for obj in objects for sym in obj.symbols
                   if sym and sym.storage == 2 and sym.section > 0}
    def calls(name):
        obj, sym = definitions[name]
        return [target.name for offset, target in sorted(obj.references(sym.section), key=lambda r: r[0])
                if target.storage == 2 and target.name.startswith('?') and not target.name.startswith('??_R')]

    for cls, targets in zip(types, expected):
        slots = calls('??_7' + cls + '@@6B@')
        if len(slots) != len(SLOTS):
            raise ValueError((cls, slots))
        for i, (slot, want) in enumerate(zip(slots, targets)):
            if slot not in definitions or not slot.startswith('?' + SLOTS[i] + '@'):
                raise ValueError((arch, cls, slot))
            if slot.startswith('?' + SLOTS[i] + '@CombatAction@@'):
                actual = DEFAULTS[i]
            else:
                helpers = [n for n in calls(slot) if n in definitions and
                           re.search(r'(?:Shared_|_00)(?:97[a-f0-9]{4})@', n)]
                if len(helpers) != 1:
                    raise ValueError((arch, cls, slot, calls(slot)))
                actual = int(helpers[0].split('@')[0].split('_')[-1], 16)
            if actual != want:
                raise ValueError((arch, cls, SLOTS[i], hex(actual), hex(want)))
    print(f'{arch}: 27 concrete COFF vtables, 135 slots verified', flush=True)



def check_registration(sources, arch, types, records, goal_objects):
    # Keep gameplay overrides out of the isolated constructor test: they pull
    # in the rest of the game. check_dispatch inspects the unsliced objects.
    include = sources / 'include'
    factory = (sources / BASE / 'combataction.cpp').read_text(encoding='latin1')
    factory = factory[factory.index('CombatAction* CombatAction::CreateCombatAction('):
                      factory.index('#include "fnv_combat_actions.inl"')]
    ctors = (sources / BASE / 'combatactions.cpp').read_text(encoding='latin1')
    ctors = ctors[ctors.index('CombatActionIgnoreBlockedTarget::CombatActionIgnoreBlockedTarget('):
                  ctors.index('// @fnv 0x0097b050')]
    ctors = re.sub(r'CombatActor\* CombatController::GetFieldBC\(\).*?\n}', '', ctors, flags=re.S)
    lookup = (sources / BASE / 'combatworldstate.cpp').read_text(encoding='latin1')
    start = lookup.index('BSSimpleList<CombatAction*>* CombatAction_GetActionsForTargetState(')
    lookup = lookup[start:lookup.index('\n}', start) + 2]
    compiler, env = find_msvc(arch)
    with TemporaryDirectory(prefix='fnv-actions-') as folder:
        temp = Path(folder)
        parts = ['#include <cstdio>', '#include "CombatAction.h"']
        for cls in types:
            header = cls + '.h'
            text = (include / header).read_text(encoding='latin1')
            text = re.sub(r'^    (?:bool|float|void) \w+\([^\n]*\) override \{[^\n]+\}\n',
                          '', text, flags=re.M)
            (temp / header).write_text(text, encoding='latin1')
            parts.append(f'#include "{header}"')
        parts.extend([factory, '#include "fnv_combat_actions.inl"', ctors, lookup,
                      '#include "combat_actions_smoke.cpp"'])
        (temp / 'registration.cpp').write_text('\n'.join(parts), encoding='latin1')
        subprocess.run([compiler, '/nologo', '/Od', '/MT', '/EHsc', '/Gy', '/std:c++17',
                        '/Zc:sizedDealloc-', '/I' + str(include), '/I' + str(ROOT / 'tools/x64'),
                        '/FI' + str(include / 'fnv_x64.h'), 'registration.cpp', *map(str, goal_objects),
                        '/link', '/OPT:REF', '/INCREMENTAL:NO', '/MACHINE:' + arch],
                       cwd=temp, env=env, check=True)
        output = subprocess.run([str(temp / 'registration.exe')], cwd=temp, check=True,
                                stdout=subprocess.PIPE, text=True, timeout=20)
        if output.stdout.splitlines() != records:
            raise ValueError(f'{arch}: PC metadata mismatch:\n{output.stdout}')
    print(f'{arch}: 16 goals, 27 actions, 20 state lists, repeated init and cleanup passed')


def check_strategies(sources, arch, path, read):
    if not is_native_coff(path, arch):
        raise ValueError((arch, path))
    # Names, factory branch order, then the three virtual targets per class.
    blocks = {0x98fe2f: 'FallBack', 0x98ff01: 'Advance', 0x98fe76: 'Flank', 0x98febd: 'Ambush'}
    tables = {
        'FallBack': (0x108d95c, 0x990b70, 0x990bd0, 0x990c10),
        'Advance': (0x108d97c, 0x990d60, 0x990e70, 0x990ec0),
        'Flank': (0x108d93c, 0x9908b0, 0x990930, 0x990ac0),
        'Ambush': (0x108d96c, 0x990c40, 0x990cb0, 0x990d30),
    }
    obj = Object(path)
    defined = {s.name: s for s in obj.symbols if s and s.storage == 2 and s.section > 0}
    expected = []
    for index, address in enumerate(struct.unpack('<4I', read(0x98ff68, 16))):
        suffix = blocks[address]
        cls = 'CombatGroupStrategy' + suffix
        table, *targets = tables[suffix]
        if list(struct.unpack('<3I', read(table, 12))) != targets:
            raise ValueError(f'Unknown PC strategy table: {cls}')
        vtable = defined['??_7' + cls + '@@6B@']
        entries = [s.name for _, s in sorted(obj.references(vtable.section), key=lambda p: p[0])
                   if s.storage == 2 and s.name.startswith('?') and not s.name.startswith('??_R')]
        if len(entries) != 3 or not all(n in defined and n.startswith(f'?{slot}@{cls}@@')
                                        for slot, n in zip(('CanExecute', 'Execute', 'Update'), entries)):
            raise ValueError((arch, cls, entries))
        name, = struct.unpack('<I', read(0x11a4ed0 + 4 * index, 4))
        label = read(name, 48).split(b'\0')[0].decode('ascii')
        expected.append(f'{index} {label} class {cls}')
    compiler, env = find_msvc(arch)
    with TemporaryDirectory(prefix='fnv-strategies-') as folder:
        exe = Path(folder) / 'strategies.exe'
        sources_cpp = [str(ROOT / 'tools/x64' / name) for name in
                       ('combat_strategy_smoke.cpp', 'fnv_native_allocator.cpp')]
        subprocess.run([compiler, '/nologo', '/Od', '/MT', '/EHsc', '/Gy', '/std:c++17',
                        '/Zc:sizedDealloc-', '/I' + str(sources / 'include'),
                        '/I' + str(ROOT / 'tools/x64'), *sources_cpp, str(path), '/Fe' + str(exe),
                        '/link', '/OPT:REF', '/INCREMENTAL:NO', '/MACHINE:' + arch],
                       cwd=folder, env=env, check=True)
        result = subprocess.run([str(exe)], cwd=folder, check=True, timeout=20,
                                stdout=subprocess.PIPE, text=True)
        if result.stdout.splitlines() != expected:
            raise ValueError((arch, expected, result.stdout))
    print(f'{arch}: four strategy classes, 12 slots, selection, cooldown and forced updates passed')


def main():
    from compare import Pe
    parser = argparse.ArgumentParser(description=__doc__)
    for option in ('x86', 'x64', 'exe'):
        parser.add_argument('--' + option, type=Path, required=True)
    args = parser.parse_args()
    pc = Pe(args.exe)

    def read(address, size):
        rva = address - pc.base
        for start, _, length, raw in pc.sections:
            if start <= rva and rva + size <= start + length:
                offset = raw + rva - start
                return pc.data[offset:offset + size]
        raise ValueError(f'Outside PC image: {address:#x}')

    expected = [struct.unpack('<5I', read(address, 20)) for address in TABLES]
    records = []
    for index in range(len(TABLES)):
        name, cost, flags = struct.unpack('<III', read(0x11a4280 + 12 * index, 12))
        label = read(name, 64).split(b'\0')[0].decode('ascii')
        records.append(f'{index} {label} {cost:08x} {flags}')

    # 00984490's case blocks, in address order. Do not use the generator's
    # goal mapping here; verify the actual dynamic type against the PC switch.
    blocks = dict(zip((0x9844db, 0x98452b, 0x98457b, 0x9845cb, 0x98461b, 0x98466b,
                       0x9846bb, 0x98470b, 0x98475b, 0x9847ab, 0x9847fb, 0x98484b,
                       0x98489b, 0x9848eb, 0x98493b, 0x984991),
                      ('KillTarget FindTarget AvoidThreats Flee ActivateCombatItem UseCombatItem '
                       'Flank FallBack Ambush ReachDestination Advance Guard Cluster HideFromTarget '
                       'FlushTarget StayInCombatArea').split()))
    for index, address in enumerate(struct.unpack('<16I', read(0x984a10, 64))):
        records.append(f'{index} class CombatGoal{blocks[address]}')
    for arch in ('x86', 'x64'):
        build = getattr(args, arch).resolve()
        sources = build / 'sources'
        report = json.loads((build / 'report.json').read_bytes())
        paths = {r['source']: Path(r['object']) for r in report['results'] if r['object']}
        owner = (sources / 'include/fnv_combat_actions.inl').read_text()
        types = re.findall(r'^ +ACTION\(COMBAT_ACTION_\w+, (\w+),', owner, re.M)
        if len(set(types)) != len(TABLES) or len(types) != len(TABLES):
            raise ValueError('Invalid native action table')
        for name in ('combataction', 'combatactions', 'combatworldstate'):
            if not is_native_coff(paths[BASE + name + '.cpp'], arch):
                raise ValueError((arch, name))
        check_dispatch(paths, arch, types, expected)
        goals = [paths[BASE + file + '.cpp'] for file in ('combatgoal', 'combatgoal_decl_variant')]
        check_registration(sources, arch, types, records, goals)
        check_strategies(sources, arch, paths[BASE + 'combatgroupstrategy.cpp'], read)


if __name__ == '__main__':
    main()
