#!/usr/bin/env python3
"""Exercise PC task-thread handles, timestamp ordering and the save clock fields."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from test_pass_pool import section

THREAD = 'src/staging/blk_00c40000_od.cpp'
CTOR = 'src/staging/blk_00c40000_od_ob1_variant.cpp'
TIME = 'src/staging/blk_00a20000_od.cpp'
SAVE = 'src/fallout_shared/tessaveloadgame.cpp'


def fixture():
    # Only the clock records are under test; no player, screenshot or game files.
    writer = section(SAVE, 'void SaveHeader::TESSaveLoadGame_SaveHeader(')
    first = writer.index('    if (!firstSaveRevision)')
    local = writer.index('    SYSTEMTIME localTime;')
    store = writer.index('    Write(apFile, &localTime,')
    return '\n'.join([
        section(CTOR, 'BSTaskThread::Semaphore::Semaphore(', end='{}'),
        section(CTOR, 'BSTaskThread::BSTaskThread('),
        section(THREAD, 'unsigned long __stdcall BSTaskThread::ThreadProc('),
        section(THREAD, 'BSTaskThread::Semaphore::~Semaphore()'),
        section(THREAD, 'BSTaskThread::~BSTaskThread()'),
        section(TIME, 'long __cdecl CompareRecordFileTimes('),
        section(SAVE, 'struct SaveHeader\n{', end='\n};'),
        'void SaveHeader::TESSaveLoadGame_SaveHeader(void* apFile, const char*) {',
        writer[first:writer.index('    const char* _c', first)],
        writer[local:writer.index('    unsigned int _image', local)],
        writer[store:writer.index(';', store)+1],
        '}',
    ])


def run():
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-imports-') as scratch:
        out = Path(scratch)
        (out / 'import_bodies.inl').write_text(fixture(), encoding='utf-8')
        for opt in ('Od', 'O2'):
            exe = out / (opt + '.exe')
            subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/W4', '/WX', '/UNDEBUG',
                            '/' + opt, '/I' + str(ROOT / 'include'), '/I' + str(out),
                            str(ROOT / 'tools/x64/win32_imports_smoke.cpp'), '/Fe' + str(exe),
                            '/link', '/INCREMENTAL:NO', '/MACHINE:X86'], cwd=out, env=env, check=True)
            subprocess.run([str(exe)], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
