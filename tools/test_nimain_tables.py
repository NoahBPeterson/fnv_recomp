#!/usr/bin/env python3
"""Check NiMain table initialization using the native game objects."""
import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc, is_native_coff
from x64_frontier import Object

MAIN = 'src/gamebryo2.2/corelibs/nimain/'
UNITS = (MAIN + 'nimath.cpp', MAIN + 'niscmextradata.cpp')


def run(arch, build, directory):
    results = json.loads((build / 'report.json').read_bytes())['results']
    paths = {r['source']: Path(r['object']) for r in results if r['object'] and not r['error']}
    objects = [paths[unit] for unit in UNITS]
    if not all(is_native_coff(path, arch) for path in objects):
        raise ValueError(f'Expected {arch} objects')
    startup = Object(paths[MAIN + 'nimainsdm.cpp'])
    init = next(s for s in startup.symbols if s and s.name.startswith('?InitializeGameSystems@@'))
    calls = {s.name for _, s in startup.references(init.section)}
    for symbol in ('?InitTrigTables@@YAXXZ', '?NiShaderConstantMapEntry__SDMInit@@YAXXZ'):
        if symbol not in calls:
            raise ValueError(f'NiMain missing {arch} startup call: {symbol}')
    cl, env = find_msvc(arch)
    image = directory / (arch + '.exe')
    subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/W4', '/WX',
                    str(ROOT / 'tools/x64/nimain_tables_smoke.cpp'), *map(str, objects),
                    '/Fe' + str(image), '/link', '/INCREMENTAL:NO', '/OPT:REF', '/MACHINE:' + arch],
                   cwd=directory, env=env, check=True)
    subprocess.run([str(image)], cwd=directory, env=env, check=True, timeout=30)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for target in ('x86', 'x64'):
        parser.add_argument('--' + target, type=Path, default=Path('out') / target)
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-nimain-') as scratch:
        for target in ('x86', 'x64'):
            run(target, getattr(args, target), Path(scratch))
