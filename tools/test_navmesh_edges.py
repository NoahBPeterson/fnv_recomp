#!/usr/bin/env python3
"""Exercise the Win32 NVEX/XNVP readers and BSA byte swapping without a retail executable."""

import argparse
from pathlib import Path
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source

PATHING = 'src/fallout_shared/pathfinding/'
EDGE = PATHING + 'navmeshedgeextrainfo.cpp'
LOAD = PATHING + 'navmesh_loadsave.cpp'
STAGING = 'src/staging/blk_00680000_od.cpp'
ARCHIVE = 'src/staging/blk_00ae0000_od.cpp'
HEADER = 'src/staging/blk_00ae0000_od_ob1_variant.cpp'


def part(path, start, stop):
    source = (ROOT / path).read_text(encoding='latin1')
    begin = source.index(start)
    return source[begin:source.index(stop, begin)]


def run(out):
    cl, env = find_msvc('x86')
    out = out.resolve()
    out.mkdir(parents=True, exist_ok=True)
    # Match the native allocator's Gamebryo interlocked declarations.
    for path in ('include/NiFixedString.h', 'include/NiGlobalStringTable.h'):
        dest = out / path
        dest.parent.mkdir(exist_ok=True)
        dest.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'),
                        encoding='latin1')
    bodies = [
        part(EDGE, '// @fnv 0x00694de0', '// @fnv 0x0069d240'),
        part(LOAD, '// @fnv 0x00694e10', 'struct E00694f20'),
        part(PATHING + 'navmesh.cpp', '// 006a1440:', '// @fnv 0x0059bb30'),
        part(PATHING + 'navmeshobstaclemanager.cpp', '// @fnv 0x006923c0', 'void __cdecl _Deallocate(void*);'),
        part(STAGING, '// @fnv 0x00692320', 'void* __cdecl operator new(unsigned int, void*);'),
        selected_bodies(ROOT, {
            'src/fallout_shared/tesfile.cpp': ('bool TESFile::IsEndianConversionRequired(',),
            'src/effectsetting.cpp': ('void __cdecl BSEndian_00407a90(',),
            PATHING + 'navmeshbounds.cpp': ('void BSEndian_00401080(',),
            PATHING + 'navmeshportal.cpp': ('void NavMeshInfoTriangleReference::LoadFormRef(',),
            EDGE: ('void EdgeExtraInfo::LoadV5(',),
            STAGING: ('unsigned int NavMeshInfoTriangleReference::SerializedSize(',
                      'unsigned int EdgeExtraInfo::GetSizeOfV5(',
                      'unsigned int EdgeExtraInfo::GetSizeOfV9(',
                      'void EdgeExtraInfo::ReadFromFile(', 'int __cdecl EdgeExtraInfo_GetSizeOfV0('),
            LOAD: ('static void LoadNavMeshEdges(',),
        }),
        part(ARCHIVE, 'struct FUN_00afd920_Class', 'struct AFD980Value'),
        part(ARCHIVE, 'struct FUN_00afdb80_cls', 'struct FUN_00afdc00_Item'),
        part(ARCHIVE, 'struct FUN_00afdb20_Class', 'extern "C" int DAT_010472d0;'),
        part(HEADER, 'struct Flag\n{', 'struct FUN_00afdb80_cls'),
        part(HEADER, 'inline void NiEndianSwap(unsigned int&', 'unsigned int FUN_00ecdb00('),
    ]
    (out / 'navmesh_edges.inl').write_text('\n'.join(bodies), encoding='latin1')
    native = ROOT / 'tools/x64'
    for option in ('/Od', '/O2'):
        image = out / f'navmesh-edges-{option[1:]}.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', option,
            '/I' + str(out), '/I' + str(out / 'include'), '/I' + str(ROOT / 'include'), '/I' + str(native),
            str(native / 'navmesh_edges_smoke.cpp'),
            str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], env=env, cwd=out, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 navmesh edge image')
        subprocess.run([image], env=env, cwd=out, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=ROOT / 'out/win32-navmesh-edges')
    run(parser.parse_args().out)
