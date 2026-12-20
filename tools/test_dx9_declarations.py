#!/usr/bin/env python3
"""Win32 CPU-only declaration + vertex lock checks. No PC binary or D3D runtime device."""

from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from x64_sources import port_source, prepare_selected_tree


DX = 'src/gamebryo2.2/corelibs/niconsolerenderer/'
METHODS = {
    'niconsolerenderer.cpp': (
        'const NiRTTI* NiShaderDeclaration::GetRTTI(',
        'NiD3DShaderRegisterEntry::NiD3DShaderRegisterEntry(',
        'NiD3DShaderDeclaration__ShaderRegisterStream::NiD3DShaderDeclaration__ShaderRegisterStream(',
        'bool NiDX9ShaderDeclaration::GenerateVertexParameters(',
        'unsigned int NiDX9ShaderDeclaration::GetVertexStride(',
        'void NiDX9ShaderDeclaration::SetSoftwareVertexProcessing(',
        'bool NiDX9ShaderDeclaration::GetSoftwareVertexProcessing(',
        'bool NiD3DShaderDeclaration::SetFloatValues(',
        'void NiD3DShaderDeclaration::SetSoftwareVertexProcessing(',
        'bool NiD3DShaderDeclaration::GetSoftwareVertexProcessing(',
        'IDirect3DVertexDeclaration9* NiD3DShaderDeclaration::GetD3DDeclaration(',
        'bool NiDX9ShaderDeclaration::SetEntry(',
    ),
    'niconsolevbmanager.cpp': ('bool __stdcall NiDX9VertexBufferManager_AllocateBufferSpace(',),
    'nigeometrygroup.cpp': ('void NiGeometryGroup::AddObject(', 'void NiGeometryGroup::RemoveObject('),
    'nistaticgeometrygroup.cpp': ('void NiStaticGeometryGroup::ReleaseChip(',),
    'nidynamicgeometrygroup.cpp': (
        'NiDynamicGeometryGroup::NiDynamicGeometryGroup(',
        'NiDynamicGeometryGroup::~NiDynamicGeometryGroup(',
        'NiGeometryGroup* __cdecl NiDynamicGeometryGroup_Create(',
        'template <class T, class TAlloc>\ninline T NiTArray<T, TAlloc>::RemoveAt(',
        'void NiDynamicGeometryGroup::ReleaseChip(',
        'NiVBDynamicSet* __cdecl CreateBufferSetData(unsigned int size, void* device, unsigned int fvf, unsigned int index)\n',
        'IDirect3DVertexBuffer9* NiVBDynamicSet::AllocateStream(',
        'NiVBChip* NiDynamicGeometryGroup::CreateChip(',
    ),
    'niunsharedgeometrygroup.cpp': (
        'NiVBChip* NiUnsharedGeometryGroup::CreateChip(',
        'void NiUnsharedGeometryGroup::ReleaseChip(',
    ),
}


def isolated_methods():
    for file, signatures in METHODS.items():
        source = port_source((ROOT / DX / file).read_text(encoding='latin1'), DX + file, 'x86')
        if file == 'nidynamicgeometrygroup.cpp':
            start = source.index('class NiVBDynamicSet : public NiMemObject')
            yield source[start:source.index('\nNiVBDynamicSet* __cdecl CreateBufferSetData(', start)]
        for signature in signatures:
            if source.count('\n' + signature) != 1:
                raise ValueError(f'Expected exactly one {signature} in {file}')
            start = source.index('\n' + signature) + 1
            opening = source.index('{', start)
            yield source[start:source.index('}', opening) + 1] if '}' in source[opening:source.index('\n', opening)] \
                else source[start:source.index('\n}', opening) + 2]

    file = DX + 'niconsoleshaderdeclaration.cpp'
    source = port_source((ROOT / file).read_text(encoding='latin1'), file, 'x86')
    # The fixture provides a recording renderer, with the real manager. Keep
    # all functions and all layout checks from the shipped declaration unit.
    yield source[source.index('extern MemoryManager g_memoryManager;'):]


def main():
    compiler, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-dx9-declarations-') as folder:
        out = Path(folder)
        prepare_selected_tree(ROOT, out, [DX + 'niconsoleshaderdeclaration.cpp',
                                          DX + 'nidynamicgeometrygroup.cpp',
                                          DX + 'nigeometrybufferdata.cpp',
                                          'src/gamebryo2.2/corelibs/nimain/niviewerstrings.cpp'], 'x86')
        (out / 'declaration_bodies.inl').write_text('\n'.join(isolated_methods()), encoding='latin1')
        native = ROOT / 'tools/x64'
        # MSVC searches including source directories recursively before /I.
        # Keep the smoke file in the same tree as every generated dependency.
        smoke = out / 'dx9_declarations_smoke.cpp'
        shutil.copyfile(native / smoke.name, smoke)
        subprocess.run([compiler, '/nologo', '/MT', '/EHsc', '/Gy', '/std:c++17', '/O2',
                        '/I' + str(out), '/I' + str(out / 'include'), '/I' + str(out / DX),
                        str(smoke),
                        '/Fe:declarations.exe', '/link', '/MACHINE:X86', '/INCREMENTAL:NO'],
                       cwd=out, env=env, check=True)
        subprocess.run([out / 'declarations.exe'], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    main()
