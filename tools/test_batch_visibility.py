#!/usr/bin/env python3
"""Win32 CPU regression for merging sorted alpha groups with ordinary passes."""

import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-batch-visibility-test'
BATCH = 'src/bsshader/bsbatchrenderer.cpp'
PRIVATE = 'src/bsshader/bsbatchrenderer_private.h'
HEADER = 'include/BSBatchRenderer.h'
SHADER = 'src/bsshader/bsshaderproperty.cpp'
BUFFER = 'src/bsshader/shaderbuffer.cpp'
GEOMETRY = 'include/NiGeometryBound.inl'
BOUND = 'src/gamebryo2.2/corelibs/nimain/nibound.cpp'
CORE = 'src/bscore/bslist_h_unit.cpp'


def fixture(sources):
    def part(path, start, stop):
        source = (sources / path).read_text(encoding='latin1')
        first = source.index(start)
        return source[first:source.index(stop, first)]

    # Use actual queue layouts, list operations and state locks. Isolate the
    # rest of the scene hierarchy and use recorders for each draw boundary.
    return '\n'.join((
        part(BOUND, 'NiBound::NiBound() = default;', '\n'),
        'NiBound DAT_011f4288;',
        selected_bodies(sources, {GEOMETRY: ('inline const NiBound& NiGeometry::GetBoundingVolume()',)}),
        part('include/BSShaderProperty.h', 'class BSShaderProperty::ShaderPassEntry\n', '// A property'),
        'namespace BSBatchPass { using RenderPass = BSShaderProperty::ShaderPassEntry; }',
        selected_bodies(sources, {SHADER: ('BSShaderProperty::ShaderPassEntry::ShaderPassEntry(',)}),
        part(HEADER, 'class NiTPointerList_BSBatchRenderer__GeometryGroup___\n', '// pdb: class BSBatchRenderer,'),
        'struct BSBatchRenderer { unsigned char pad[0x2c]; ActiveList kActivePassIndexList;',
        part(HEADER, '    int iGroupingAlphas;', '    BSBatchRenderer(unsigned int'),
        part(HEADER, '    void UpdateVisibility(', '\n};'),
        'void RenderBatches(unsigned, unsigned, bool); ~BSBatchRenderer(); };',
        '#pragma pack(push, 4)',
        '#include "BSBatchPassList.h"',
        part(PRIVATE, 'class BSBatchRenderer__GeometryGroup\n', '#pragma pack(pop)'),
        '#pragma pack(pop)',
        part(PRIVATE, 'void __cdecl ClearPassList(', 'FNV_STATIC_ASSERT('),
        '#include "bsbatchrenderer_pass_list.inl"',
        part(BATCH, 'class NiTListItem_BSBatchRenderer__GeometryGroup___\n', '// @fnv 0x00b9aec0'),
        selected_bodies(sources, {BATCH: ('BSBatchRenderer__GeometryGroup::~BSBatchRenderer__GeometryGroup(',)}),
        part(BUFFER, 'int DAT_011ff9d8[21]', 'static_assert('),
        selected_bodies(sources, {BUFFER: (
            'void InitializeShaderBufferTables(', 'void __cdecl BSRenderState_SetRenderState(',
            'void __cdecl BSRenderState_SetZWriteEnable(', 'void __cdecl BSRenderState_SetDepthBias(',
        )}),
        '#include "bsbatchrenderer_visibility.inl"',
    ))


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'fixture'
    for path in (BATCH, PRIVATE, HEADER, SHADER, BUFFER, GEOMETRY, BOUND, CORE, 'include/BSShaderProperty.h',
                 'include/NiFixedString.h', 'include/NiGlobalStringTable.h',
                 'include/NiTPointerAllocator.h', 'include/NiLayoutCheck.h',
                 'src/bsshader/bsbatchrenderer_alpha_pool.inl', 'src/bsshader/bsbatchrenderer_pass_list.inl',
                 'src/bsshader/bsbatchrenderer_visibility.inl'):
        target = sources / path
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'),
                          encoding='latin1')
    (OUT / 'visibility_bodies.inl').write_text(fixture(sources), encoding='latin1')
    native = ROOT / 'tools/x64'
    image = OUT / 'visibility.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
        '/I' + str(OUT), '/I' + str(sources / 'src/bsshader'), '/I' + str(sources / 'include'),
        '/I' + str(ROOT / 'include'), '/I' + str(ROOT / 'src/bsshader'),
        '/I' + str(ROOT / 'src/bscore'), '/I' + str(native),
        str(native / 'batch_visibility_smoke.cpp'), str(sources / CORE),
        str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
        '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], env=env, cwd=OUT, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Expected a Win32 batch-visibility test')
    subprocess.run([image], env=env, cwd=OUT, check=True, timeout=15)


if __name__ == '__main__':
    run()
