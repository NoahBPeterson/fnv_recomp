#!/usr/bin/env python3
"""Win32 grass cache lifetimes with the production pool, game allocator and a recording scene."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, prepare_headers, section

SHADER = 'src/bsshader/tallgrassshaderproperty.cpp'
GROUP = 'src/bsshader/tallgrassgroup.cpp'
GEOMETRY = 'src/fallout_shared/pathfinding/navmeshobstaclemanager_o2_variant.cpp'
BOUNDS = 'src/staging/blk_00bc0000_o2.cpp'
MESH = 'src/gamebryo2.2/corelibs/nimain/'
VIEWER = MESH + 'niviewerstrings.cpp'


def bodies():
    return '\n'.join((
        section('tools/x64/fnv_native_niobject.inl', 'const NiRTTI NiObject::ms_RTTI(', end=';'),
        section('tools/x64/fnv_native_niobject.inl', 'const NiRTTI FnvStartup::NiObjectNETRTTI(', end=';'),
        section('tools/x64/fnv_native_node.inl', 'const NiRTTI FnvStartup::NiAVObjectRTTI(', end=';'),
        section('include/NiGeometryRTTI.inl', 'namespace NiGeometryTypes'),
        section(MESH + 'nigeometry.cpp', 'const NiRTTI* NiGeometry::GetRTTI() const'),
        section(MESH + 'nitribasedgeom_iso_variant.cpp', 'const NiRTTI* NiTriBasedGeom::GetRTTI() const'),
        section(MESH + 'nitrishape.cpp', 'const NiRTTI* NiTriShape::GetRTTI() const'),
        section(MESH + 'nitristrips.cpp', 'const NiRTTI* NiTriStrips::GetRTTI() const'),
        section('tools/x64/fnv_native_niobject.inl', 'void AppendViewerString('),
        section(VIEWER, 'char* NiViewerStrings_NiGetViewerString_Title('),
        section(VIEWER, 'char* __cdecl NiGetViewerString_00a7d510('),
        section(VIEWER, 'char* __cdecl NiGetViewerString_00a7d5a0('),
        section(VIEWER, 'char* NiGetViewerString_00a7d5e0('),
        section(MESH + 'nigeometry.cpp', 'void NiGeometry::GetViewerStrings('),
        section(MESH + 'nitribasedgeom_iso_variant.cpp', 'void NiTriBasedGeom::GetViewerStrings('),
        section(MESH + 'nitrishape.cpp', 'void NiTriShape::GetViewerStrings('),
        section(MESH + 'nitristrips.cpp', 'void NiTriStrips::GetViewerStrings('),
        section('src/staging/blk_00c00000_o2.cpp', 'const NiRTTI* __cdecl TallGrassTriShape_GetRTTI()'),
        section('src/staging/blk_00c00000_o2.cpp', 'const NiRTTI* __cdecl TallGrassTriStrips_GetRTTI()'),
        section(BOUNDS, 'inline bool IsKindOfType('),
        section(BOUNDS, '__forceinline NiPoint3::NiPoint3('),
        section(BOUNDS, 'static __forceinline float Lower(', 'static __forceinline float Upper('),
        section(BOUNDS, 'inline NiPoint3 NiPoint3::operator-(', 'inline float NiPoint3::Length()\n'),
        section(BOUNDS, 'bool FUN_00bd8f90::PushEntry('),
        section(BOUNDS, 'struct GrassSphere', 'void FUN_00bd8f90::UpdateGroupBound()'),
        section(BOUNDS, 'struct S_00bd6150_Foo', end='\n};'),
        section(BOUNDS, 'struct BoundDataBlock\n', 'void S_00bd6150_Foo::DistantLODGroup_UpdateGroupBound()'),
        section(SHADER, 'unsigned long DAT_011c9f6c;', 'TallGrassShaderProperty::TallGrassCacheData::~TallGrassCacheData()'),
        section(SHADER, 'unsigned long TallGrassShaderProperty::GetCacheIdentifier()'),
        section(SHADER, 'void TallGrassShaderProperty::RemoveAllGrass()'),
        section(SHADER, 'void TallGrassShaderProperty::ClearCaches()'),
        'template<>\n' + section(SHADER, 'void GrassGeometryBase::SetAt('),
        section(GROUP, 'void FUN_00bd8f90::Reset()'),
        section(GROUP, 'FUN_00bd8f90::~FUN_00bd8f90()'),
    ))


def run():
    runtime = ROOT / 'tools/x64'
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-grass-cache-') as job:
        out = Path(job)
        (out / 'include').mkdir()
        prepare_headers(out / 'include', runtime)
        for path in (GEOMETRY, 'src/bsshader/tallgrass_cache.h', 'src/bsshader/tallgrass_geometry.h',
                     'src/bsshader/tallgrassgroup.h', 'src/bsshader/tallgrassshaderproperty_decls.h',
                     'include/NiGeometryRTTI.h', 'include/NiPointer.h', 'include/NiRefObject.h', 'include/MemoryManager.h',
                     'include/NiTMapStorage.inl', 'include/NiTPointerMap.h', 'include/NiTStringTemplateMap.h',
                     'include/NiTPointerList.h', 'include/NiTListItem.h'):
            dest = out / path
            dest.parent.mkdir(parents=True, exist_ok=True)
            dest.write_text(native(path), encoding='latin1')
        (out / 'grass_cache_bodies.inl').write_text(bodies(), encoding='latin1')
        exe = out / 'grass_cache.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/std:c++17', '/Zc:sizedDealloc-',
            '/I' + str(out), '/I' + str(out / 'include'), '/I' + str(ROOT / 'include'), '/I' + str(runtime),
            '/FI' + str(runtime / 'fnv_x64.h'), str(runtime / 'grass_cache_smoke.cpp'), str(out / GEOMETRY),
            str(runtime / 'fnv_native_allocator.cpp'), str(runtime / 'fnv_native_global_new.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', '/OPT:REF',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected Win32 grass cache test')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
