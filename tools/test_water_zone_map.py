#!/usr/bin/env python3
"""Run the real Win32 water-zone extra, list accessors and scalar map in isolation."""
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-water-zone-map-test'
LIST = 'src/fallout_shared/extradatalist.cpp'
EXTRA = 'src/fallout_shared/extradataobjects.cpp'
NATIVE = ROOT / 'tools/x64'


def fixture(sources):
    native = (NATIVE / 'fnv_native_tes_extra_list.inl').read_text(encoding='latin1')

    def region(start, end):
        pos = native.index(start)
        return native[pos:native.index(end, pos)]

    objects = (sources / EXTRA).read_text(encoding='latin1')
    # Keep the same explicit map instantiation and compiler-generated destructor.
    ctor = objects.index('ExtraWaterZoneMap::ExtraWaterZoneMap()')
    dtor = next(line for line in objects.splitlines() if line.startswith('ExtraWaterZoneMap::~ExtraWaterZoneMap()'))
    policy = next(line for line in objects.splitlines() if line.startswith('FNV_INSTANTIATE_SCALAR_MAP(WaterZone*,'))
    return '\n'.join((
        region('std::recursive_mutex& NativeExtraListLock()', 'struct CellEditorIDExtra'),
        region('void ClearExtraChain(', '\n}\n}\n\nBSExtraData::') + '\n}',
        region('BSExtraData::BSExtraData(', 'ExtraActorCause::~ExtraActorCause()'),
        selected_bodies(sources, {LIST: ('bool __cdecl BaseExtraList_IsHighUseExtra(int aeType)',
                                         'ExtraDataList::ExtraDataList()')}),
        region('BSExtraData* BaseExtraList::AddExtra(', 'void ExtraDataList::RemoveNonPersistentCellData()'),
        objects[ctor:objects.index('\n\n', ctor)], dtor,
        selected_bodies(sources, {
            EXTRA: ('void ExtraWaterZoneMap::SetInWaterZone(',),
            LIST: ('TESObjectREFR* ExtraDataList::SetInWaterZone(', 'bool ExtraDataList::GetInWaterZone(',
                   'WaterZone* ExtraDataList::GetFirstWaterZone()', 'NiTMap<WaterZone*, int>* ExtraDataList::GetWaterZoneMap('),
        }),
        '#include "NiScalarMapInstances.inl"',
        policy,
    ))


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'fixture'
    for path in (LIST, EXTRA, 'include/BSExtraData.h', 'include/BaseExtraList.h', 'include/ExtraDataList.h',
                 'include/WaterZone.h', 'include/ExtraWaterZoneMap.h', 'include/NiLayoutCheck.h',
                 'include/NiFixedString.h', 'include/NiGlobalStringTable.h', 'include/MemoryManager.h',
                 'include/NiTMapStorage.inl', 'include/NiTMapMutation.inl', 'include/NiTMapLookup.inl', 'include/NiScalarMapInstances.inl', 'include/NiTMap.h',
                 'include/NiTMapBase.h', 'include/NiTMapItem.h', 'include/DFALL.h', 'include/NiTMapIteration.inl'):
        dest = sources / path
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'), encoding='latin1')

    (OUT / 'water_zone_map_bodies.inl').write_text(fixture(sources), encoding='latin1')
    exe = OUT / 'water-zones.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
        '/I' + str(OUT), '/I' + str(sources / 'include'), '/I' + str(ROOT / 'include'), '/I' + str(NATIVE),
        str(NATIVE / 'water_zone_map_smoke.cpp'), str(NATIVE / 'fnv_native_allocator.cpp'),
        str(NATIVE / 'fnv_native_global_new.cpp'), '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(exe, 'x86'):
        raise RuntimeError('Expected a Win32 water-zone map executable')
    subprocess.run([exe], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
