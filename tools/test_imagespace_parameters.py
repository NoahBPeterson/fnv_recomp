#!/usr/bin/env python3
"""Win32 checks for image-space parameter selection independent of device startup."""
import hashlib
import subprocess

from build_niobject import BUILD, PROVIDERS
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import section
from x64_sources import prepare_selected_tree

OUT = ROOT / 'out/win32-dec14-imagespace-parameter-test'
UNIT = 'src/bsshader/imagespacemanager.cpp'
FRAME = 'src/fallout/misc/main.cpp'
STAGE = 'src/staging/blk_00b80000_o2.cpp'
HIT = 'src/staging/blk_00c00000_o2.cpp'


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'sources'
    prepare_selected_tree(ROOT, sources, [UNIT], 'x86')
    parts = [
        section('src/bsshader/imagespaceeffectparam.h', 'NiColorA::NiColorA(float fR,'),
        section(UNIT, 'ImageSpaceModifierParameterData DAT_011ff940{};',
                'void ImageSpaceManager::ResetToBaseParameterData()'),
        section(UNIT, '// @fnv 0x00b8b270'),
        section(UNIT, 'struct ImageSpaceModifierRampState', 'void ImageSpaceManager::EndParamModifiers()'),
        section(UNIT, 'void ImageSpaceManager::InitDefaultParameter()'),
        section(UNIT, 'float ImageSpaceLighting::luminanceRamp =',
                'float ImageSpaceLighting::sunlightDimmer;', end=';'),
        section(UNIT, 'struct ImageSpaceParameterSink', 'void ImageSpaceManager::ApplyCurrentParameterData('),
        section(UNIT, 'void ImageSpaceManager::ResetWeatherData()'),
        section(UNIT, 'void ImageSpaceManager::BeginParamModifiers()'),
        section(UNIT, 'void ImageSpaceManager::EndWeatherModifiers()'),
        section(UNIT, 'void ImageSpaceManager::ApplyTintColorParamModifierWeather(',
                'void ImageSpaceManager::SetFadeColorParamModifier('),
        section(STAGE, 'void ImageSpaceManager::SetBaseParameters(',
                'void ImageSpaceManager::SetOverrideParameters('),
        section(STAGE, 'void ImageSpaceManager::AccumulateComponentValues('),
        section(FRAME, 'float ImageSpaceModifierState::currentTime;',
                'void __cdecl TESImageSpaceModifier_AdvanceCurrentTime('),
        section(FRAME, 'unsigned char ImageSpaceModifierState::enabled = 1;',
                'unsigned char __cdecl TESImageSpaceModifier_GetEnable()'),
        section('src/fallout_shared/tesscriptfunctions.cpp', 'void SetImageSpaceModifiersEnable('),
        section(HIT, 'int __cdecl ImageSpaceEffectGetHit_IsActive()'),
    ]
    if 'offsetof(ImageSpaceManager, WeatherParameterData) == 0xb4' not in parts[1]:
        raise RuntimeError('Missing image-space layout checks')
    (sources / 'parameters.inl').write_text('\n'.join(parts) + '\n', encoding='latin1')
    instance = 'src/fallout_shared/imagespacemodifierinstance.cpp'
    lists = 'src/bscore/bssimplelist.cpp'
    lifetime = [
        section(lists, 'template <class T> BSSimpleList<T>::BSSimpleList() :',
                'template<> void BSSimpleList<ModifierItem>::Remove('),
        section(instance, 'ImageSpaceModifierInstance::ImageSpaceModifierInstance('),
        section(instance, 'ImageSpaceModifierInstance::~ImageSpaceModifierInstance()'),
        section(instance, 'ImageSpaceModifierInstanceTemp::ImageSpaceModifierInstanceTemp('),
        section(instance, 'ImageSpaceModifierInstanceTemp::~ImageSpaceModifierInstanceTemp()', end=';'),
        section(instance, 'float ImageSpaceModifierInstance::GetTime()'),
        section(instance, 'bool ImageSpaceModifierInstanceTemp::IsExpired()'),
        section('src/fallout_shared/magic/effectitemlist.cpp', 'int __cdecl BSsprintf('),
        section('src/staging/blk_00520000_od.cpp', 'void ImageSpaceModifierInstanceTemp::PrintInfo('),
        section(UNIT, 'ImageSpaceManager* ImageSpaceManager::BSShaderManager_GetImageSpaceManager()'),
        section(FRAME, 'void Main::OnIdle_UpdateImageSpace('),
    ]
    (sources / 'modifier_lifetime.inl').write_text('\n'.join(lifetime) + '\n', encoding='latin1')
    cell = 'src/fallout_shared/tesobjectcell.cpp'
    world = 'src/fallout_shared/tesworldspace.cpp'
    extra = 'tools/x64/fnv_native_tes_extra_list.inl'
    routing = [
        section(extra, 'std::recursive_mutex& NativeExtraListLock()'),
        section(extra, 'BSExtraData* FindExtra('),
        section(extra, 'BSExtraData* BaseExtraList::GetExtraData(unsigned char type) {',
                'BSExtraData* BaseExtraList::GetExtraData(unsigned char type) const'),
        section('tools/x64/fnv_native_tes_cell.inl', 'ExtraDataList* TESObjectCELL::GetExtraDataList()', end=' }'),
        section('tools/x64/fnv_native_tes_cell_offset.inl', 'TESWorldSpace* TESObjectCELL::GetParentWorldSpace()'),
        section('src/fallout_shared/extradatalist.cpp', 'TESImageSpace* ExtraDataList::GetImageSpace()'),
        section('src/fallout_shared/sky/sky.cpp', 'unsigned char TESObjectCELL::GetFakeExterior()'),
        section(world, 'bool TESObjectCELL::IsCellInterior() const'),
        section(world, 'bool TESWorldSpace::GetParentUseFlag('),
        section(world, 'TESWorldSpace* TESWorldSpace::GetParentWorld(PARENT_USE_FLAG'),
        section(world, 'TESImageSpace* TESWorldSpace::GetUsableImageSpace()'),
        section(cell, 'TESImageSpace* TESObjectCELL::GetImageSpace()'),
        section(cell, 'TESImageSpace* TESObjectCELL::GetUsableImageSpace()'),
    ]
    (sources / 'parameter_routing.inl').write_text('\n'.join(routing) + '\n', encoding='latin1')
    native = ROOT / 'tools/x64'
    for opt in ('Od', 'O2'):
        image = OUT / f'parameters-{opt}.exe'
        subprocess.run([
            cl, '/nologo', '/std:c++17', '/' + opt, '/EHsc', '/MT', '/Zc:sizedDealloc-',
            '/FI' + str(sources / 'include/fnv_x64.h'),
            '/I' + str(sources / 'include'), '/I' + str(sources), '/I' + str(native),
            '/I' + str(sources / 'src/bsshader'),
            str(native / 'imagespace_parameters_smoke.cpp'),
            *(str(BUILD / f'{name}.lib') for name in PROVIDERS),
            str(native / 'fnv_native_global_new.cpp'), '/Fe:' + str(image),
            '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], env=env, cwd=OUT, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 image-space parameter test')
        result = subprocess.run([image], cwd=OUT, env=env, check=True, timeout=15, stdout=subprocess.PIPE)
        # PC B8AD70: 36 stores into a zero-initialized record, not 38.
        if hashlib.sha256(result.stdout).hexdigest() != '2f81d1629d3176a13826568db62ae9b4eee5d09d3bd67680f5f43e6cbe09230d':
            raise RuntimeError(f'{opt} initialized parameter bytes differ from the PC record')
        print(f'Win32 {opt}: modifier lifetime, cell routing, lighting, DOF passes, radial modes, PC settings, clock, override, weather, tint, fade, blur and double vision passed')


if __name__ == '__main__':
    run()
