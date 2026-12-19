#!/usr/bin/env python3
"""Run the native queue, real producers, semaphore and allocator on both Windows targets."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from x64_sources import prepare_selected_tree


def run(arch, directory):
    cl, env = find_msvc(arch)
    out = directory / arch
    out.mkdir()
    queue = 'src/bssystem/bspackedtaskqueue_h_unit.cpp'
    prepare_selected_tree(ROOT, out, [queue], arch)
    flags = ['/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/Gw', '/std:c++17', '/Zc:sizedDealloc-',
             '/I' + str(out / 'include'), '/FI' + str(out / 'include/fnv_x64.h')]
    support = ('fnv_native_oei_io.cpp', 'fnv_native_allocator.cpp', 'task_queue_smoke.cpp')
    sources = [str(ROOT / 'tools/x64' / name) for name in support]
    image = out / 'tasks.exe'
    subprocess.run([cl, *flags, '/W4', '/WX', '/wd4099', '/wd4201', '/wd4324', '/MP4',
                    str(out / queue), *sources, '/Fe' + str(image), '/link', '/INCREMENTAL:NO',
                    '/OPT:REF', '/MACHINE:' + arch, 'user32.lib'],
                   cwd=out, env=env, check=True)
    result = subprocess.run([str(image)], cwd=out, env=env, check=True, timeout=30,
                            stdout=subprocess.PIPE, text=True)
    print(f'{arch}: {result.stdout}', end='', flush=True)
    return result.stdout


if __name__ == '__main__':
    with TemporaryDirectory(prefix='fnv-tasks-') as scratch:
        if run('x86', Path(scratch)) != run('x64', Path(scratch)):
            raise SystemExit('Queue behavior differs between Windows x86 and x64')
