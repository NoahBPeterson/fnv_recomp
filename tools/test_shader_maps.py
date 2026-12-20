#!/usr/bin/env python3
"""Exercise the PC shader maps and real three-word node pool in isolation."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import RENDERER, section, native


def run():
    cl, env = find_msvc('x86')
    src = RENDERER + 'nid3dshaderfactory.cpp'
    programs = RENDERER + 'nid3dshaderprogramfactory.cpp'
    nimain = 'src/gamebryo2.2/corelibs/nimain/'
    base = nimain + 'nitmapbase.inl'
    raw = 'NiTMapBase<NiTPointerAllocator<unsigned int>, const char*, NiShader*>::'
    core = 'src/bscore/bscoremessage.cpp'
    asm = RENDERER + 'console/nid3dshaderprogramcreatorasm_console.cpp'
    handler = 'src/staging/blk_00c20000_od.cpp'
    bodies = '\n'.join((
        section('src/gamebryo2.2/corelibs/nisystem/console/nisystem.cpp', 'int NiStricmp('),
        section(RENDERER + 'nid3dutility.cpp', 'struct SplitPathOutputBuffers',
                'bool __cdecl NiD3DUtility_GetFileExtension('),
        section(programs, 'NiD3DShaderProgramFactory::CreatorMap* NiD3DShaderProgramFactory::ms_pkShaderCreators =',
                'void NiD3DShaderProgramFactory::UnregisterShaderCreator('),
        section(src, 'template<> bool ShaderLibraryMapBase::RemoveAt('),
        'template<>\n' + section(src, 'void ShaderLibraryMapBase::GetNext('),
        'template<>\n' + section(src, 'void ShaderMapBase::GetNext('),
        section(base, 'template<> bool ShaderLibraryMapBase::GetAt('),
        section(RENDERER + 'nid3dshaderfactory_noehsc_variant.cpp',
                'template<> void ShaderLibraryMapBase::SetAt('),
        'template<>\n' + section(base, 'bool ' + raw + 'GetAt('),
        'template<>\n' + section(base, 'bool ' + raw + 'RemoveAt('),
        'template<>\n' + section(nimain + 'nitstringmap.inl', 'void ' + raw + 'SetAt('),
        section(programs, 'using ProgramDirNode = ', 'void NiD3DShaderProgramFactory::RemoveAllProgramDirectories('),
        section(programs, 'FNV_NI_LAYOUT_CHECK(ProgramFactorySize,',
                'NiD3DPixelShader* NiD3DShaderProgramFactory::CreatePixelShaderFromBuffer('),
        section(src, '// @fnv 0x00e91f20', 'void NiD3DShaderFactory::RemoveAllProgramDirectories('),
        section(RENDERER + 'nid3dutility.cpp', 'bool __cdecl NiD3DUtility_GetSplitPath('),
        section('src/bsmenu/shader_o2_variant.cpp', 'int __cdecl NiShaderFactory_ReportError('),
        section('tools/x64/fnv_native_archive_io.cpp', 'bool NiFile_Access(const char* name, NiFile::OpenMode',
                'bool NiFile_Access(const char* name, int mode)'),
        section(nimain + 'nishader.h', '__forceinline bool NiShader::IsKindOfType('),
        section(nimain + 'nishader.h', 'NiShader* NiShader::DynamicCast(const NiRTTI*'),
        section(core, 'BSCoreMessage* BSCoreMessage::ms_pkMessage =', 'BSCoreMessage* BSCoreMessage::vf05('),
        section('src/bsmain/messagehandler.h', 'MessageHandler* MessageHandler::pHandler =', end=';'),
        section(handler, 'int __cdecl MessageHandler::Report('),
        section(handler, 'MessageHandler::MessageHandler(', 'unsigned MessageHandler::vf04('),
        section(handler, 'MessageHandler::~MessageHandler('),
        section('src/staging/blk_00c20000_od_ob1_variant.cpp', 'void __cdecl MessageHandler_InitSDM()\n{'),
        section(handler, 'void __cdecl MessageHandler_Init('),
        section(src, 'void NiD3DShaderFactory::_SDMInit('),
        section(src, 'NiD3DShaderFactory::NiD3DShaderFactory('),
        section(src, 'NiD3DShaderFactory::~NiD3DShaderFactory('),
        section(src, 'void NiD3DShaderFactory::SetRenderer('),
        section(src, 'NiShader* NiD3DShaderFactory::RetrieveShader('),
        section(src, 'bool NiD3DShaderFactory::IsDefaultShader('),
        section(src, 'NiD3DShaderFactory* NiD3DShaderFactory::ms_pkD3DFactory =', end=';'),
        section(src, 'NiD3DShaderFactory* NiD3DShaderFactory::GetShaderFactory('),
        section('src/staging/blk_00e80000_o2.cpp', 'void NiD3DShaderFactory__SDMShutdown()'),
        section(src, 'void NiD3DShaderFactory::PurgeAllShaderRendererData('),
        section(src, 'void NiD3DShaderFactory::RestoreAllShaderRendererData('),
        section(RENDERER + 'niconsolerenderer.cpp', 'void NiDX9Renderer::RegisterD3DShader(',
                'void NiDX9Renderer::PurgeAllD3DShaders('),
        section(src, '// Slots 16/19', 'const char* NiD3DShaderFactory::GetPlatform()', end='}'),
        section(src, 'extern int __cdecl NiSprintf(', 'void NiD3DShaderFactory::RemoveAllShaders('),
        section(programs, 'bool NiD3DShaderProgramFactory_ResolveShaderFileName('),
        section(RENDERER + 'console/nid3dshaderprogramcreator_console.cpp',
                'unsigned NiD3DShaderProgramCreator::ms_uiShaderCreationFlags =', end=';'),
        section(asm, 'struct ShaderLoader', 'bool FUN_00e98080_shell::NiD3DShaderProgramCreatorAsm_LoadShaderCodeFromBuffer('),
        section(src, '// @fnv 0x00e92270', 'bool NiD3DShaderFactory::ReleaseShader('),
        section(src, 'void NiD3DShaderFactory::RemoveAllLibraries('),
        section(src, 'void NiD3DShaderFactory::InsertLibrary('),
        section(src, 'NiShaderLibrary* NiD3DShaderFactory::FindLibrary(',
                'NiShaderLibrary* NiD3DShaderFactory::GetNextLibrary('),
    ))
    interface = RENDERER + 'nid3dshaderinterface.cpp'
    device_bodies = '\n'.join((
        section(RENDERER + 'nid3dshader.cpp', 'NiD3DShaderInterface::NiD3DShaderInterface()'),
        section(RENDERER + 'nid3dshader.cpp', 'const NiRTTI* NiD3DShaderInterface::GetRTTI('),
        section(interface, 'bool NiD3DShaderInterface::Initialize('),
        section(interface, 'void NiD3DShaderInterface::SetShaderObject('),
        section(interface, 'NiD3DShaderInterface::~NiD3DShaderInterface('),
        section(programs, 'IDirect3DDevice9* NiD3DShaderProgramFactory::ms_pkD3DDevice =',
                'void NiD3DShaderProgramFactory::SetD3DRenderer('),
        section(interface, 'IDirect3DDevice9* NiD3DShaderProgramCreator::ms_pkD3DDevice =',
                'void NiD3DShaderProgramCreator::SetD3DRenderer('),
        section(RENDERER + 'console/nid3dshaderprogramcreator_console.cpp',
                'IDirect3DVertexShader9* __stdcall NiD3DShaderProgramCreator::CreateVertexHandle(',
                'IDirect3DPixelShader9* __stdcall NiD3DShaderProgramCreator::CreatePixelHandle('),
    ))
    headers = BUILD / 'sources/include'
    for name in ('BSCoreMessage.h', 'MessageHandler.h', 'NiDX9Renderer.h', 'NiD3DShaderInterface.h', 'NiD3DShaderMaps.inl', 'NiShaderLibraryMap.h', 'NiShaderLibrary.h',
                 'NiD3DProgramErase.inl', 'NiD3DShaderProgramCreator.h', 'NiShaderError.h', 'NiD3DXShader.h',
                 'NiD3DVertexShader.h', 'NiD3DPixelShader.h', 'NiD3DShaderProgram.h',
                 'NiD3DShaderMapStorage.inl', 'NiD3DProgramMaps.inl', 'NiTMapIteration.inl',
                 'NiTStringPointerMap.h', 'NiTPointerMap.h', 'NiTStringTemplateMap.h',
                 'NiD3DShaderFactory.h', 'NiD3DShaderProgramFactory.h', 'NiShaderFactory.h', 'NiShader.h'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Stale shader map input: {name}')
    if (headers / 'fnv_native_dx9_programs.inl').read_bytes() != (ROOT / 'tools/x64/fnv_native_dx9_programs.inl').read_bytes():
        raise RuntimeError('Stale native DX9 programs')
    renderer = 'tools/x64/fnv_native_dx9_renderer.inl'
    native_programs = '\n'.join((
        '#include "fnv_native_dx9_programs.inl"',
        '#include "NiDX9Renderer.h"',
        'namespace FnvStartup {',
        'static NiDX9Renderer* shaderServiceRenderer = nullptr;',
        section(renderer, 'IDirect3DDevice9* ActiveProgramDevice() noexcept'),
        '}',
        section(renderer, 'void _NiFree_00aa10f0(void*);', 'void FnvStartup::FreeLegacyShaderCode('),
    ))
    with TemporaryDirectory(prefix='fnv-shader-maps-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        out = Path(tmp)
        (out / 'native_programs.cpp').write_text(native_programs, encoding='latin1')
        (out / 'program_maps.cpp').write_text('#include "NiD3DProgramMaps.inl"\n', encoding='latin1')
        (out / 'shader_map_methods.inl').write_text(bodies, encoding='latin1')
        (out / 'shader_device_methods.inl').write_text(device_bodies, encoding='latin1')
        for name in ('direct.fx', 'Alpha/other.fx', 'Alpha/same.fx', 'Beta/same.fx', 'Shaders/Water/other.fx'):
            path = out / name
            path.parent.mkdir(parents=True, exist_ok=True)
            path.touch()
        for opt in ('Od', 'O2'):
            exe = out / ('maps_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + tmp, '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_maps_smoke.cpp'), str(out / 'program_maps.cpp'),
                str(out / 'native_programs.cpp'), str(ROOT / 'tools/x64/shader_recording_device.cpp'),
                str(ROOT / 'tools/x64/shader_device_smoke.cpp'), str(BUILD / 'NiD3DShaderState.lib'),
                str(BUILD / 'NiShaderLibrary.lib'), str(BUILD / 'NiRefObject.lib'),
                str(BUILD / 'NiShaderFactoryBase.lib'), str(BUILD / 'NiShaderFactoryState.lib'),
                str(BUILD / 'NiGlobalConstantMap.lib'), str(BUILD / 'NiGlobalConstantEntry.lib'),
                str(BUILD / 'NiShaderBase.lib'), str(BUILD / 'NiShaderRTTI.lib'),
                str(BUILD / 'NiRTTI.lib'), str(BUILD / 'NiStrings.lib'), str(BUILD / 'NiSprintf.lib'),
                str(BUILD / 'NiD3DXShader.lib'), str(BUILD / 'NiMemObject.lib'), '/Fe:' + str(exe),
                '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 shader map test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
