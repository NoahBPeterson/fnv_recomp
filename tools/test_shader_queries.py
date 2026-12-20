#!/usr/bin/env python3
"""Win32 accumulator query lifecycle; no graphics hardware or retail executable needed."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section
from x64_sources import prepare_selected_tree

ACCUM = 'src/bsshader/bsshaderaccumulator.cpp'
PASS = 'src/bsshader/bsshaderproperty.cpp'
BOUND = 'src/gamebryo2.2/corelibs/nimain/nibound.cpp'
SUN = 'src/fallout_shared/sky/sun.cpp'
AVOBJECT = 'tools/x64/fnv_native_avobject.inl'
REF = 'tools/x64/fnv_native_nirefobject.inl'


def fixture():
    return '\n'.join((
        section(BOUND, 'NiBound::NiBound() = default;', end=';'),
        section('src/bsshader/bsshaderproperty_decls.h', 'struct BSShaderPropertyLightSlot', end='\n};'),
        section(PASS, 'BSShaderProperty::ShaderPassEntry::ShaderPassEntry('),
        section(ACCUM, 'class ReferenceVolume', 'void BSShaderAccumulator::ClearAllBoundVolumes()'),
        section(ACCUM, 'void BSShaderAccumulator::AddAndUpdateBoundVolume('),
        section(ACCUM, 'void BSShaderAccumulator::RemoveBoundVolume('),
        section(ACCUM, 'void BSShaderAccumulator::ClearSunQueries()', 'bool BSShaderAccumulator::CheckVolumeState('),
        section(ACCUM, 'void BSShaderAccumulator::PollQuery('),
        section(ACCUM, 'void BSShaderAccumulator::UpdateQueries('),
        section(ACCUM, 'void BSShaderAccumulator::RenderGeometryPass('),
        section(REF, 'void NiRefObject::IncRefCount('),
        section(REF, 'void NiRefObject::DecRefCount('),
        section(AVOBJECT, 'float NiAVObject::GetWorldScale('),
        section(AVOBJECT, 'void NiAVObject::SetWorldScale('),
        section(SUN, 'void Sun::CalculateSunGlare('),
        section(SUN, 'void Sun::StartSunOcclusion('),
        section(SUN, 'void Sun::StopSunOcclusion('),
        section(SUN, 'float Sun::GetSunOcclusionPercent('),
    ))


def run():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    with TemporaryDirectory(prefix='fnv-accum-queries-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [ACCUM, SUN], 'x86')
        (out / 'query_bodies.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'query_test.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/Od', '/EHsc', '/std:c++17',
            '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
            '/I' + str(runtime), str(runtime / 'shader_queries_smoke.cpp'),
            str(runtime / 'fnv_native_allocator.cpp'),
            '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected a Win32 query test')
        subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
