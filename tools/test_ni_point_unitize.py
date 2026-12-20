#!/usr/bin/env python3
"""Exercise the real Win32 NiPoint3 provider after build_niobject.py."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import time

from build_niobject import BUILD, PROVIDERS
from build_x64 import ROOT, find_msvc
from link_x64 import SDK_LIBRARIES, is_native_image
from x64_frontier import I386, Object


def run(point):
    provider = Object(point)
    if provider.machine != I386 or not any(
            s and s.section > 0 and s.storage == 2 and s.name == '?Unitize_004a0c10@NiPoint3@@QAEXXZ'
            for s in provider.symbols):
        raise RuntimeError(f'Expected the Win32 NiPoint3::Unitize provider in {point}')
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-ni-unitize-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        exe = out / 'ni_point_unitize.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17',
            '/I' + str(ROOT / 'include'), str(ROOT / 'tools/x64/ni_point_unitize_smoke.cpp'),
            str(point), *(str(BUILD / (name + '.lib')) for name in PROVIDERS if name != 'NiPoint3'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', *SDK_LIBRARIES,
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 point test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
        finally:
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--coff', type=Path, help='test a specific native nipoint3.obj')
    args = parser.parse_args()
    if args.coff:
        run(args.coff.resolve())
    else:
        point, = (BUILD / 'obj').glob('*-nipoint3.obj')
        run(point)
