#!/usr/bin/env python3
"""Exercise the Win32 D3D pass lifecycle using the native allocator and state cache."""

import re
import subprocess
from functools import lru_cache
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_shader_pool import UNITS as STAGE_POOL
from test_texture_stage_apply import UNIT as PASS, fixture as texture_stage
from x64_sources import port_source

RENDERER = 'src/gamebryo2.2/corelibs/niconsolerenderer/'
BLOCK = 'src/staging/blk_00e60000_o2.cpp'
STAGES = 'src/staging/blk_00e80000_o2.cpp'
ARRAY = 'src/staging/blk_00e80000_o2_ehsc_noehsc_variant.cpp'
GROW = 'src/unmapped/nismartpointer_o2_variant.cpp'
NO_LIGHTING = 'src/bsshader/bsshadernolighting.cpp'
BRIDGE = 'tools/x64/fnv_native_dx9_renderer.inl'


@lru_cache(maxsize=None)
def native(path):
    source = (ROOT / path).read_text(encoding='latin1')
    return source if path.startswith('tools/') else port_source(source, path, 'x86')


def section(path, first, last=None, end='\n}'):
    """Extract complete definitions by unique signature, never saved line numbers."""
    source = '\n' + native(path)
    marker = '\n' + first
    if source.count(marker) != 1:
        raise RuntimeError(f'Expected a single {first!r} in {path}')
    start = source.index(marker) + 1
    anchor = source.index('\n' + last, start) if last else start
    return source[start:source.index(end, anchor) + len(end)]


def state_groups():
    group = RENDERER + 'nid3drenderstategroup.cpp'
    return [
        'extern "C" {\n' + section(BRIDGE, 'void* DAT_0126f710 =', end='\n}'),
        'namespace FnvStartup {\n' + section(BRIDGE, 'void SetRenderState(') + '\n' +
        section(BRIDGE, 'void RestoreRenderState(') + '\n}',
        section(BLOCK, 'RenderStateGroupPool* DAT_0126f718 =', end=';'),
        section(BLOCK, 'RenderStateEntryPool* DAT_0126f71c =', end=';'),
        section('src/bsshader/bsshader.cpp', 'D3DRenderStateGroup::D3DRenderStateGroup('),
        section('src/bsshader/bsshader.cpp',
                'D3DRenderStateGroup::NiD3DRenderStateEntry::NiD3DRenderStateEntry('),
        section(PASS, 'template <>\nShaderBlockPool<RenderStateEntry>::Block::Block('),
        section(PASS, 'template <>\nShaderBlockPool<RenderStateEntry>::Block::~Block('),
        section(PASS, 'RenderStateEntry* D3DRenderStateGroup::FindRenderStateEntry('),
        section(RENDERER + 'nid3dpass.inl', 'void D3DRenderStateGroup::ReleaseEntries(',
                'void D3DRenderStateGroup::ReleaseRenderStateGroup('),
        section(RENDERER + 'nid3dpass_noehsc_variant.cpp', 'D3DRenderStateGroup* CreateRenderStateGroups('),
        section('src/gamebryo2.2/corelibs/nimain/nitpool.inl',
                'template <>\nShaderBlockPool<D3DRenderStateGroup>::Block::Block(', 'void RenderStateGroupPool::Grow('),
        section(group, 'template <class Pool>\nstatic auto* TakeRenderStateSlot('),
        section(group, 'D3DRenderStateGroup* D3DRenderStateGroup::GetCurrentRenderStateGroup('),
        section(group, 'unsigned int D3DRenderStateGroup::ApplyGroupEntries('),
        section(group, 'unsigned int D3DRenderStateGroup::RestoreRenderStates('),
        section(group, 'void D3DRenderStateGroup::SetRenderState('),
        section(group, 'void D3DRenderStateGroup::RemoveRenderState('),
        section(BLOCK, 'template <>\nShaderBlockPool<D3DRenderStateGroup>::Block::~Block('),
        section(BLOCK, 'static RenderStateEntry* UnlinkRenderStateEntry('),
        section(BLOCK, 'RenderStateEntry* D3DRenderStateGroup::RemoveRSEntryFromSavedList('),
        section(BLOCK, 'RenderStateEntry* D3DRenderStateGroup::RemoveRSEntryFromNoSaveList('),
        section(BLOCK, 'void __cdecl NiD3DRenderStateGroup_InitializePools('),
        section(BLOCK, 'void DeleteRenderStateGroups('),
        section(BLOCK, 'void RenderStateEntryPool::Grow('),
        section(BLOCK, 'D3DRenderStateGroup::~D3DRenderStateGroup('),
        section(BLOCK, 'void __cdecl NiD3DRenderStateGroup_ShutdownPools('),
    ]


def fixture():
    # Pull in the stage test's production stage tables, setup and state submission.
    # INJECT_GROUP_FAILURE is never defined here.
    parts = state_groups() + [
        section(BLOCK, 'StagePool* DAT_0126f6cc =', end=';'),
        section(STAGES, 'StageStatePool* DAT_0126f9a0 =', end=';'),
        section(RENDERER + 'nid3dshaderinterface.cpp', 'FnvStartup::DX9RenderState* BSStageState::groupRenderer =', end=';'),
        section('src/bsshader/bsbatchrenderer.cpp', 'void* BSStageState::textures[16] =', end=';'),
        section('src/bsshader/bsbatchrenderer.cpp', 'unsigned int BSStageState::maxAnisotropy =', end=';'),
        section(PASS, 'namespace BSStageState\n{\n    unsigned int maxBlendStages ='),
        texture_stage(),
    ]
    for path, signatures in STAGE_POOL.items():
        for signature in signatures:
            if not signature.startswith('void BeamTextureState::Clear'):
                parts.append(section(path, signature))

    parts.extend((
        section('src/bsshader/bsshader.cpp', 'inline void ReleaseShaderPass('),
        section(STAGES, 'void __cdecl ClearSpawnedObject('),
        section(ARRAY, 'NiD3DPass* __cdecl CreatePassArray('),
        section(GROW, 'template <>\nShaderBlockPool<NiD3DPass>::Block::Block(', 'void NiD3DPassPool::Grow('),
        section(PASS, '#ifndef _WIN64\nstatic_assert(sizeof(NiD3DPass)', 'template <> void PassStageArray::RemoveAll('),
        section(PASS, 'void NiD3DPass::CreateD3DPass(NiPointer<', 'void NiD3DPass::DestroyPass('),
        section(PASS, 'void __cdecl FreePointerArray(NiPointer<BeamStage>*',
                'namespace fnv_00e80150 {', end='\n}  // namespace fnv_00e80150'),
        section(PASS, 'template <> void PassStageArray::SetSize('),
        section(PASS, 'template <> void PassStageArray::SetAt('),
        section(STAGES, 'template <class Pass>\nstatic int InstallPassStage(',
                'int StageSet::NiD3DPass_SetStage('),
        section(NO_LIGHTING, 'template <> __forceinline NiPointer<NiD3DPass>& NiPointer<NiD3DPass>::operator=('),
        section(NO_LIGHTING, 'template <> inline NiPointer<NiD3DPass>::~NiPointer()'),
        section(PASS, 'unsigned int NiD3DPass::PostProcessRenderingPass(', 'NiD3DPass::NiD3DPass('),
        section(PASS, 'template <>\nShaderBlockPool<NiD3DPass>::Block::~Block('),
        section(PASS, 'static IDirect3DDevice9* PassDevice(', 'void __cdecl NiD3DTextureStage_DisableStage('),
        section(PASS, 'static void SetPassSoftwareVP(', 'NiD3DPass::~NiD3DPass('),
        section(PASS, '#ifndef _WIN64\nstatic_assert(offsetof(NiSkinPartition::Partition, m_pkBuffData)',
                'unsigned NiD3DPass::SetupShaderPrograms('),
    ))
    return '\n'.join(parts)


def program_setters():
    return '\n'.join((
        section('src/bsshader/shadowlightshader.cpp', 'void NiD3DPass::SetVertexShader('),
        section('src/bsshader/bsshaderbloodsplatter.cpp', 'void NiD3DPass::SetPixelShader('),
    ))


def fragment():
    source = RENDERER + 'niconsolefragmentshader.cpp'
    return '\n'.join((
        section('include/NiD3DShaderState.inl', 'NiD3DPass* DAT_0126f74c =', end=';'),
        section(NO_LIGHTING, 'template <> __forceinline NiPointer<NiD3DVertexShader>& NiPointer<NiD3DVertexShader>::operator=('),
        section(NO_LIGHTING, 'template <> __forceinline NiPointer<NiD3DPixelShader>& NiPointer<NiD3DPixelShader>::operator=('),
        program_setters(),
        section(source, 'bool __stdcall NiDX9FragmentShader_BindGPUProgram('),
        section(source, 'bool __stdcall NiDX9FragmentShader_AppendRenderPass('),
        section(source, 'bool __stdcall NiDX9FragmentShader_SetAlphaBlend('),
    ))


def water_pass():
    water = 'src/bsshader/watershader.cpp'
    return '\n'.join((
        section('src/bsshader/bsshader.cpp', 'void __cdecl ConfigureBeamStage('),
        section('src/bsshader/shadowlightshader.cpp', 'inline D3DRenderStateGroup* NiD3DPass::GetRenderStateGroup('),
        section('src/nid3dpass.h', 'void NiD3DPass::SetAlphaBlendMode('),
        section(water, 'unsigned int WaterPassState::pixelMasks[74]', end=';'),
        section(water, 'bool WaterShader::LoadStagesAndPasses()'),
    ))


def prepare_headers(out, runtime, fixture_name='pass_pool_smoke.cpp'):
    # A quoted include resolves next to the including header first. Use the
    # same native substitutions for nested dependencies (e.g. NiFixedString
    # pulls in Win32's NiGlobalStringTable) as for the top-level headers.
    includes = re.compile(r'(?m)^\s*#\s*include\s*"([^"]+)"')
    pending = []
    for name in (fixture_name, 'fnv_native_allocator.cpp'):
        pending.extend(includes.findall((runtime / name).read_text(encoding='latin1')))
    while pending:
        name = pending.pop()
        if (out / name).exists() or not (ROOT / 'include' / name).is_file():
            continue
        if Path(name).name != name:
            raise RuntimeError(f'Unexpected nested header path {name}')
        source = native('include/' + name)
        (out / name).write_text(source, encoding='latin1')
        pending.extend(includes.findall(source))


def run():
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-pass-pool-') as folder:
        out = Path(folder)
        runtime = ROOT / 'tools/x64'
        prepare_headers(out, runtime)
        (out / 'pass_pool.inl').write_text(fixture(), encoding='latin1')
        (out / 'fragment_pass.inl').write_text(fragment(), encoding='latin1')
        (out / 'water_pass.inl').write_text(water_pass(), encoding='latin1')
        image = out / 'pass_pool.exe'
        subprocess.run([
            cl, '/nologo', '/MT', '/O2', '/EHsc', '/Gy', '/std:c++17',
            '/I' + str(out), '/I' + str(runtime),
            str(runtime / 'pass_pool_smoke.cpp'), str(runtime / 'fnv_native_allocator.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86', '/OPT:REF',
        ], cwd=out, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 pass-pool executable')
        subprocess.run([image], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
