#!/usr/bin/env python3
"""Check the Win32 batch-index handoff without linking or starting Direct3D."""

import re
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-batch-tls-tests'
SHADER = 'src/bsshader/'
TASK = SHADER + 'mtrenderingsystem_o2_variant.cpp'
UTILITY = SHADER + 'bsshaderutil_decl_variant.cpp'
ACCUMULATOR = SHADER + 'bsshaderaccumulator.cpp'


def fixture():
    OUT.mkdir(parents=True, exist_ok=True)
    for unit in (TASK, UTILITY, ACCUMULATOR):
        path = OUT / unit
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(port_source((ROOT / unit).read_text(encoding='latin1'), unit, 'x86'),
                        encoding='latin1')
    accum = (OUT / ACCUMULATOR).read_text(encoding='latin1')
    definition, = re.findall(r'^thread_local unsigned BSBatchRendererIndex\s*=\s*0;', accum, re.M)
    # A separate object, as in the game. Avoid depending on unrelated graphics methods.
    (OUT / 'batch_index.cpp').write_text('#include "BSBatchRendererIndex.h"\n' + definition + '\n')
    task = (OUT / TASK).read_text(encoding='latin1')

    def part(start, stop):
        first = task.index(start)
        return task[first:task.index(stop, first)]

    bodies = [
        selected_bodies(OUT, {UTILITY: ('void BSShaderUtil_AccumulateScene(',)}),
        'namespace AccumTaskDetail {',
        part('template <class T> class NiPointer_AccumTaskDetail', 'class Class0xa4'),
        part('struct TaskItem\n', '// @fnv 0x00ba3390'),
        selected_bodies(OUT, {TASK: ('void __fastcall MTRenderingSystem_AddAccumTask(',)}),
        '}',
        part('struct TaskRecordMt\n', 'extern TaskRecordMt'),
        'static TaskRecordMt DAT_012000e4[23];',
        selected_bodies(OUT, {TASK: ('static inline void Release(NiRefObject*&',
                                     'void MTRenderingSystem_TaskThreadCallback()')}),
    ]
    (OUT / 'batch_index_bodies.inl').write_text('\n'.join(bodies), encoding='latin1')


def run():
    fixture()
    cl, env = find_msvc('x86')
    exe = OUT / 'batch-index.exe'
    subprocess.run([cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/W4',
                    '/I' + str(ROOT / 'include'), '/I' + str(OUT),
                    str(ROOT / 'tools/x64/batch_index_smoke.cpp'), str(OUT / 'batch_index.cpp'),
                    '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86'],
                   cwd=OUT, env=env, check=True)
    if not is_native_image(exe, 'x86'):
        raise RuntimeError('Expected a Win32 test executable')
    subprocess.run([exe], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
