#!/usr/bin/env python3
"""Exercise the Win32 accumulator's room map with BSCore's real pointer pool."""

from pathlib import Path
import subprocess
import tempfile

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from x64_sources import port_source


def run(out):
    cl, env = find_msvc('x86')
    native = ROOT / 'tools/x64'
    core = 'src/bscore/bslist_h_unit.cpp'
    shader = 'src/bsshader/accumulator_rooms.inl'
    header = 'include/BSShaderAccumulator.h'
    sources = out / 'fixture'
    for path in (core, shader, header, 'include/NiTMap.h', 'include/NiTMapIteration.inl',
                 'include/NiTPointerAllocator.h', 'include/NiFixedString.h', 'include/NiGlobalStringTable.h',
                 'include/NiTPointerMap.h', 'include/NiTMapBase.h', 'include/NiTMapItem.h',
                 'include/NiLayoutCheck.h', 'include/NiTMapStorage.inl', 'include/NiTMapMutation.inl', 'include/NiTMapLookup.inl'):
        target = sources / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'),
                          encoding='latin1')
    owner = (sources / header).read_text(encoding='latin1')
    start = owner.index('    NiTPointerMap<NiAVObject*, bool> kRoomSharedMap;')
    (out / 'room_fields.inl').write_text(owner[start:owner.index('\n};', start)], encoding='latin1')
    image = out / 'accumulator_rooms.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
        '/I' + str(out), '/I' + str(sources / 'src/bsshader'), '/I' + str(sources / 'include'),
        '/I' + str(ROOT / 'include'), '/I' + str(ROOT / 'src/bscore'), '/I' + str(native),
        str(native / 'accumulator_rooms_smoke.cpp'), str(sources / core),
        str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 room-map test')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    with tempfile.TemporaryDirectory(prefix='fnv-rooms-') as folder:
        run(Path(folder))
