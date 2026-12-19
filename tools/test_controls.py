#!/usr/bin/env python3
"""Test native input transitions on both targets without accessing real devices."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import time

from build_x64 import ROOT, find_msvc
from x64_sources import prepare_selected_tree


def run(arch, directory):
    cl, env = find_msvc(arch)
    out = directory / arch
    out.mkdir()
    image = out / 'controls.exe'
    subprocess.run([cl, '/nologo', '/MT', '/O2', '/EHsc', '/std:c++17', '/W4', '/WX', '/UNDEBUG',
                    str(ROOT / 'tools/x64/controls_smoke.cpp'), '/Fe' + str(image), '/link',
                    '/INCREMENTAL:NO', '/MACHINE:' + arch, 'dinput8.lib', 'dxguid.lib', 'user32.lib'],
                   cwd=out, env=env, check=True)
    result = subprocess.run([str(image)], cwd=out, env=env, check=True, timeout=15,
                            stdout=subprocess.PIPE, text=True)
    # A recently exited image can still have a short-lived sharing lock.
    # Retry just that file, not the test or unrelated cleanup errors.
    for attempt in range(21):
        try:
            image.unlink()
            break
        except PermissionError as error:
            if error.winerror != 32 or attempt == 20:
                raise
            time.sleep(0.1)
    prepare_selected_tree(ROOT, out, (), arch)
    flags = [cl, '/nologo', '/MT', '/O2', '/EHsc', '/std:c++17', '/UNDEBUG',
             '/I' + str(out / 'include'), '/FI' + str(out / 'include/fnv_x64.h'),
             str(ROOT / 'tools/x64/menu_options_smoke.cpp')]
    menu = out / 'options.exe'
    subprocess.run([*flags, '/Fe' + str(menu), '/link', '/INCREMENTAL:NO', '/MACHINE:' + arch],
                   cwd=out, env=env, check=True)
    checked = subprocess.run([str(menu)], cwd=out, env=env, check=True, timeout=15,
                             stdout=subprocess.PIPE, text=True)
    negative = subprocess.run([*flags, '/DNEGATIVE_LABEL_COUNT', '/c'], cwd=out, env=env,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
    if negative.returncode == 0 or b'StartMenu option label count mismatch' not in negative.stdout:
        raise SystemExit(f'{arch}: expected the deliberate label mismatch to fail its static assertion: {negative.stdout!r}')
    message = result.stdout + checked.stdout + 'wrong label count rejected: OK\n'
    print(f'{arch}: {message}', end='', flush=True)
    return message


if __name__ == '__main__':
    with TemporaryDirectory(prefix='fnv-controls-') as scratch:
        if run('x86', Path(scratch)) != run('x64', Path(scratch)):
            raise SystemExit('Input behavior differs between Windows x86 and x64')
