#!/usr/bin/env python3
"""Exercise Win32 NiUVController with compiled scene providers after build_niobject.py."""

import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_niobject import BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from test_pass_pool import section
from x64_sources import prepare_selected_tree


ANIM = 'src/gamebryo2.2/corelibs/nianimation/'
MAIN = 'src/gamebryo2.2/corelibs/nimain/'
CONTROLLER = ANIM + 'niuvcontroller.cpp'
PARTS = {
    CONTROLLER: (
        'const unsigned char* NiUVController::GetUOffsetKeys(',
        'const unsigned char* NiUVController::GetVOffsetKeys(',
        'const unsigned char* NiUVController::GetUTilingKeys(',
        'const unsigned char* NiUVController::GetVTilingKeys(',
        'void NiUVController::LoadBinary(',
        'void NiUVController::LinkObject(',
        'bool NiUVController::RegisterStreamables(',
        'void NiUVController::SaveBinary(',
        'bool NiUVController::IsEqual(',
        'bool NiUVController::TargetIsRequiredType(',
        'void NiUVController::SetTarget(',
        'void NiUVController::Update(',
        'void NiUVController::OnPreDisplay(',
    ),
    MAIN + 'nitribasedgeom_iso_variant.cpp': (
        'void NiTriBasedGeom::LinkObject(',
        'const NiRTTI* NiTriBasedGeom::GetRTTI(',
        'void NiTriBasedGeom::GetViewerStrings(',
        'void NiTriBasedGeom::LoadBinary(',
        'void NiTriBasedGeom::ReplaceModelData(',
    ),
    MAIN + 'nitimecontroller.cpp': (
        'void NiTimeController::ProcessClone(',
        'void NiTimeController::LoadBinary(',
        'void NiTimeController::LinkObject(',
        'bool NiTimeController::RegisterStreamables(',
        'void NiTimeController::SaveBinary(',
        'bool NiTimeController::IsEqual(',
        'void NiTimeController::Start(',
        'void NiTimeController::Stop(',
        'void NiTimeController::SetTarget(',
        'bool NiTimeController::DontDoUpdate(',
    ),
    ANIM + 'nibonelodcontroller_od_variant.cpp': (
        'int __cdecl NiStream_RegisterObjectLoader_Thunk(',
        'bool NiBSBoneLODController::TargetIsRequiredType(',
        'const NiRTTI* NiBSBoneLODController::GetRTTI(',
        'void NiBSBoneLODController::CopyMemberData(',
        'void NiBSBoneLODController::GetViewerStrings(',
        'bool NiBSBoneLODController::RegisterStreamables(',
        'void NiBSBoneLODController::LinkObject(',
        'void NiBSBoneLODController::SaveBinary(',
        'void NiBSBoneLODController::PostLinkObject(',
        'bool NiBSBoneLODController::ProcessEntries_00c53cf0(',
    ),
    ANIM + 'nibonelodcontroller_od_variant_ob1_variant.cpp': (
        'void* LinkSet::operator new(',
        'void LinkSet::operator delete(',
        'LinkSet::~LinkSet(',
        'void LinkSet::Append(',
        'NiBSBoneLODController::SubObj::~SubObj(',
        'void NiBSBoneLODController::SubObj::Resize(',
        'void NiBSBoneLODController::SubObj::SetAt(',
        'void NiBSBoneLODController::SubObj::SetAtGrow(',
        'NiBSBoneLODController::~NiBSBoneLODController(',
        'NiObject* __cdecl NiBSBoneLODController_CreateObject(',
        'NiObject* NiBSBoneLODController::MakeClone(',
        'void NiBSBoneLODController::ProcessClone(',
        'bool NiBSBoneLODController::IsEqual(',
        'void NiBSBoneLODController::LoadBinary(',
    ),
    'src/staging/blk_00c40000_od.cpp': (
        'void NiBSBoneLODController::BuildBoneMap(',
    ),
    'src/staging/blk_00c40000_od_ob1_variant.cpp': (
        'bool NiBSBoneLODController::ProcessScene(',
        'void NiBSBoneLODController::CollectMarkedBones(',
        'bool NiBSBoneLODController::InitializeData(',
        'void NiBSBoneLODController::FindBoneRootNodes(',
        'void NiBSBoneLODController::CleanUp(',
        'bool NiBSBoneLODController::SetBoneLOD(',
    ),
    ANIM + 'nifloatkey.cpp': ('float NiFloatKey::InterpolatePosition(',),
    'src/staging/blk_00a60000_o2.cpp': ('NiPoint2* NiGeometryData::NiGeometryData_GetTextureSet(',),
}


def production_methods():
    header = MAIN + 'nitimecontroller.h'
    return '\n'.join((
        section(header, 'inline NiTimeController* NiObjectNET::GetControllers()',
                'inline unsigned int NiStream::GetFileVersion() const', end=' }'),
        section(header, 'template <class T> void NiBinaryStreamLoad(',
                'template <class T> void ReadBinaryValue('),
        section(header, 'inline void NiTimeController::SetForceUpdate(',
                'inline bool GetControllerComputeScaledTime(', end=' }'),
        section(MAIN + 'nitimecontroller.cpp', 'static const float kNegInfinity =', end=';'),
        section(MAIN + 'nitimecontroller.cpp', 'NiTimeController::NiTimeController()', end='{}'),
        section(MAIN + 'nitimecontroller.cpp', 'NiTimeController::~NiTimeController()', end=';'),
        section(MAIN + 'nitimecontroller.cpp', 'template <class T> inline void BinarySave_a6d730(',
                'template <class T> inline void Save_a6d730('),
        section(ANIM + 'nibonelodcontroller_od_variant_ob1_variant.cpp',
                'NiBSBoneLODController::NiBSBoneLODController()', end='{}'),
        section('src/generated/global_object_initializers.cpp',
                'const NiRTTI NiBSBoneLODController::ms_RTTI(', end=';'),
        section('src/generated/global_object_initializers_o2.cpp',
                'const NiRTTI NiBoneLODController::ms_RTTI(', end=';'),
        section(MAIN + 'nitristrips.cpp', 'NiTriBasedGeom::NiTriBasedGeom() throw()', end=';'),
        section(MAIN + 'nitribasedgeom_iso_variant.cpp', 'NiTriBasedGeom::~NiTriBasedGeom()', end=';'),
        selected_bodies(ROOT, PARTS),
    ))


def run(out, headers, ni_libs=BUILD):
    libs = [ni_libs.resolve() / (name + '.lib') for name in (*SCENE_CONSUMERS, *PROVIDERS)]
    if not all(path.is_file() for path in libs):
        raise SystemExit('Run tools/build_niobject.py before the UV controller test')
    if headers is None:
        headers = out / 'sources'
        prepare_selected_tree(ROOT, headers, [CONTROLLER], 'x86')
    else:
        headers = headers.resolve()
        if not (headers / 'include/fnv_x64.h').is_file():
            raise SystemExit('Expected a prepared sources tree containing include/fnv_x64.h')

    cl, env = find_msvc('x86')
    (out / 'uv_controller_bodies.inl').write_text(production_methods(), encoding='latin1')
    support = ROOT / 'tools/x64'
    image = out / 'uv-controller.exe'
    subprocess.run([
        cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Zc:sizedDealloc-', '/MP4', '/FIintrin.h',
        '/DFNV_TEST_COMPILED_NIOBJECT', '/I' + str(headers / 'include'),
        '/I' + str(headers / MAIN), '/I' + str(out), '/I' + str(support),
        '/FI' + str(headers / 'include/fnv_x64.h'),
        str(support / 'uv_controller_smoke.cpp'),
        str(ROOT / ANIM / 'nibonelodcontroller.cpp'),
        str(ROOT / 'src/bscore/bsspinlock_h_unit.cpp'),
        *(str(support / (name + '.cpp')) for name in (
            'fnv_native_scene_stream', 'fnv_native_nistream', 'fnv_native_nistream_strings',
            'fnv_native_extradata', 'fnv_native_nistream_load', 'fnv_native_packed_collision',
            'fnv_native_global_new')),
        *map(str, libs), '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        'user32.lib', 'advapi32.lib',
    ], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 UV controller test executable')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-headers', type=Path, metavar='SOURCES',
                        help='Use an existing prepared Win32 sources tree, without changing it')
    parser.add_argument('--ni-libs', type=Path, default=BUILD, help='Precompiled Win32 provider libraries')
    args = parser.parse_args()
    with TemporaryDirectory(prefix='fnv-uv-') as directory:
        run(Path(directory), args.reuse_headers, args.ni_libs)
