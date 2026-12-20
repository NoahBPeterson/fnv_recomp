#!/usr/bin/env python3
"""Exercise the shader pass list, active-light selection and real Win32 heap."""
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_active_lights import light_queries
from test_pass_pool import section
from x64_sources import prepare_selected_tree

PASS = 'src/bsshader/bsshaderproperty.cpp'
MANAGER = 'src/bsshader/bsshadermanager.cpp'
TREE = 'src/staging/blk_00ba0000_o2.cpp'
TILE = 'src/bsshader/tileshaderproperty.cpp'


def fixture():
    # Extract actual implementations without dragging in the shader compiler,
    # GPU, or a different copy of the allocator.
    return '\n'.join((
        light_queries(),
        section(MANAGER, 'template <class T> inline NiPointer<T>::~NiPointer()'),
        section(MANAGER, 'template <> inline NiPointer<BSShaderAccumulator>::NiPointer()',
                'BSShaderAccumulator* BSShaderManager::GetAccumulator()'),
        section('src/bsshader/bsshaderproperty_decls.h', 'struct BSShaderPropertyLightSlot', end='\n};'),
        *(section(PASS, prefix) for prefix in (
            'bool BSShaderProperty::GetFlag(',
            'void BSShaderProperty::SetFlag(',
            'void BSShaderProperty::SetMotionBlurred(',
            'void* BSShaderProperty::ShaderPassEntry::operator new(',
            'void BSShaderProperty::ShaderPassEntry::operator delete(',
            'void* BSShaderProperty::ShaderPassList::operator new(',
            'void BSShaderProperty::ShaderPassList::operator delete(',
            'void BSShaderProperty::ShaderPassList::PassArray::operator delete(',
            'BSShaderProperty::ShaderPassList::PassArray::PassArray(',
            'BSShaderProperty::ShaderPassList::PassArray::~PassArray()',
            'void BSShaderProperty::ShaderPassList::PassArray::SetSize(',
            'void BSShaderProperty::ShaderPassList::PassArray::SetAt(',
            'BSShaderProperty::ShaderPassList::ShaderPassList(',
            'BSShaderProperty::ShaderPassList::~ShaderPassList()',
            'BSShaderProperty::ShaderPassEntry::ShaderPassEntry(',
            'void BSShaderProperty::ShaderPassEntry::AllocateLightArray(',
            'void BSShaderProperty::ShaderPassEntry::FreeLightArray(',
            'void __cdecl BSShaderProperty::ShaderPassEntry::BSShaderProperty_RenderPass_SetLights(',
            'void BSShaderProperty::ShaderPassEntry::ReleaseStorage()',
            'void BSShaderProperty::ShaderPassList::Add(',
            'void BSShaderProperty::CheckCreateRenderPassArray(',
            'void BSShaderProperty::FreeRenderPasses()',
        )),
        section(TREE, 'class SpeedTreeLeafShaderProperty : public BSShaderLightingProperty',
                'BSShaderProperty::ShaderPassList* SpeedTreeLeafShaderProperty::GetRenderPasses('),
        section(TILE, 'BSShaderProperty::ShaderPassList* TileShaderProperty::GetRenderPasses('),
        section('src/staging/blk_00bc0000_o2.cpp', 'struct Settings383',
                'void Owner383::TallGrassGroup_SetGrassParam('),
    ))


def run():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    with TemporaryDirectory(prefix='fnv-shader-lists-') as temp:
        out = Path(temp)
        env.update(TMP=temp, TEMP=temp)
        prepare_selected_tree(ROOT, out, [PASS, TILE], 'x86')
        (out / 'shader_pass_list.inl').write_text(fixture(), encoding='latin1')
        for optimize in ('Od', 'O2'):
            exe = out / ('shader_pass_list_' + optimize + '.exe')
            subprocess.run([
                compiler, '/nologo', '/MT', '/' + optimize, '/EHsc', '/std:c++17',
                '/FI' + str(out / 'include/fnv_x64.h'), '/I' + temp, '/I' + str(out / 'include'),
                '/I' + str(runtime), str(runtime / 'shader_pass_list_smoke.cpp'),
                str(runtime / 'fnv_native_allocator.cpp'), '/Fe:' + str(exe),
                '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
            ], cwd=out, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 pass-list image')
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
