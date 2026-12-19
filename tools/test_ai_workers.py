#!/usr/bin/env python3
"""Build and run the game AI workers with deterministic frame callbacks."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from x64_sources import prepare_selected_tree


def run(arch, directory):
    cl, env = find_msvc(arch)
    out = directory / arch
    out.mkdir()
    units = ('src/bscore/console/bsthread_console.cpp', 'src/bscore/bslineartaskthread_h_unit.cpp',
             'src/fallout/ai/ailineartaskthread.cpp', 'src/fallout/ai/ailineartaskthread_h_unit.cpp',
             'src/bssystem/bspackedtaskqueue_h_unit.cpp', 'src/bssystem/bstaskletmanager.cpp',
             'src/bssystem/console/bsconsoletaskletmanager.cpp',
             'src/fallout_shared/pathfinding/pathmanager_ctxr_variant.cpp')
    prepare_selected_tree(ROOT, out, units, arch)
    flags = ['/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/Gw', '/std:c++17', '/Zc:sizedDealloc-',
             '/I' + str(out / 'include'), '/FI' + str(out / 'include/fnv_x64.h')]
    support = ('fnv_native_oei_io', 'fnv_native_allocator', 'fnv_native_havok_memory',
               'fnv_native_havok_monitor', 'fnv_native_havok_system', 'fnv_native_media_threads', 'ai_worker_smoke')
    files = [str(out / name) for name in units]
    files.extend(str(ROOT / 'tools/x64' / (name + '.cpp')) for name in support)
    image = out / 'workers.exe'
    subprocess.run([cl, *flags, '/MP4', '/W3', *files, '/Fe' + str(image), '/link', '/INCREMENTAL:NO',
                    '/OPT:REF', '/MACHINE:' + arch, 'user32.lib'], cwd=out, env=env, check=True)
    result = subprocess.run([str(image)], cwd=out, env=env, check=True, timeout=30,
                            stdout=subprocess.PIPE, text=True)
    print(f'{arch}: {result.stdout}', end='', flush=True)
    return result.stdout


if __name__ == '__main__':
    with TemporaryDirectory(prefix='fnv-workers-') as scratch:
        if run('x86', Path(scratch)) != run('x64', Path(scratch)):
            raise SystemExit('AI worker behavior differs between Windows targets')
