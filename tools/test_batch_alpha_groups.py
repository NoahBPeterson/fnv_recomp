#!/usr/bin/env python3
"""Isolate Win32 alpha sorting and release from the surrounding GPU draw code."""

import re
import subprocess

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


OUT = ROOT / 'out/win32-dec14-alpha-group-test'
BATCH = 'src/bsshader/bsbatchrenderer.cpp'
ACCUM = 'src/bsshader/bsshaderaccumulator.cpp'
BOUND = 'src/gamebryo2.2/corelibs/nimain/nibound.cpp'
CORE = 'src/bscore/bslist_h_unit.cpp'


def fixture(sources):
    def read(path):
        return (sources / path).read_text(encoding='latin1')

    def part(text, start, stop):
        first = text.index(start)
        return text[first:text.index(stop, first)]

    renderer = read(BATCH)
    accum = read(ACCUM)
    header = read('include/BSBatchRenderer.h')
    private = read('src/bsshader/bsbatchrenderer_private.h')
    tls, = re.findall(r'^thread_local unsigned BSBatchRendererIndex\s*=\s*0;', accum, re.M)
    bound, = re.findall(r'^NiBound::NiBound\(\) = default;', read(BOUND), re.M)
    fallback, = re.findall(r'^NiBound DAT_011f4288;', read(BOUND), re.M)
    # Keep the actual list, pass and geometry types. Isolate only the camera,
    # accumulator and renderer state from their unrelated constructors/vtables.
    fields = part(header, '    int iGroupingAlphas;', '    BSBatchRenderer(unsigned int')
    return '\n'.join([
        bound, fallback, tls,
        part(renderer, 'struct SortGeom\n', '// @fnv 0x00b98b20'),
        part(header, 'class NiTPointerList_BSBatchRenderer__GeometryGroup___\n', '// pdb: class BSBatchRenderer,'),
        'struct BSBatchRenderer { unsigned char beforeGrouping[0x34];',
        fields,
        part(header, '    void AddSortedGroup(', '    void FUN_00b99730();'),
        part(header, '    float ComputeAlphaDepth(', '\n};'),
        '    void ClearAllGroups(int) { std::abort(); }',  # No child renderers in this test.
        '};',
        '#pragma pack(push, 4)',
        part(private, 'class BSBatchRenderer__PassList\n', '#pragma pack(pop)'),
        '#pragma pack(pop)',
        '#include "bsbatchrenderer_pass_list.inl"',
        part(renderer, 'class NiTListItem_BSBatchRenderer__GeometryGroup___\n', '// @fnv 0x00b9aec0'),
        selected_bodies(sources, {BATCH: (
            'void BSBatchRenderer__GeometryGroup::ClearPassTextureSlots(',
            'BSBatchRenderer__GeometryGroup::~BSBatchRenderer__GeometryGroup(',
            'void BSBatchRenderer::AddSortedGroup(', 'void BSBatchRenderer::ReleaseGeometryGroups(',
            'void BSBatchRenderer::ClearAlphaLists(',
            'float BSBatchRenderer::ComputeAlphaDepth(',
        )}),
        selected_bodies(sources, {ACCUM: (
            'void BSShaderAccumulator::StartGroupingAlphas(', 'void BSShaderAccumulator::StopGroupingAlphas(',
            'void BSShaderAccumulator::RenderAlphaGeometry(',
        )}),
    ])


def run():
    cl, env = find_msvc('x86')
    sources = OUT / 'fixture'
    for path in (BATCH, ACCUM, BOUND, CORE, 'include/BSBatchRenderer.h',
                 'include/NiFixedString.h', 'include/NiGlobalStringTable.h',
                 'include/NiTPointerAllocator.h', 'include/NiLayoutCheck.h',
                 'src/bsshader/bsbatchrenderer_private.h',
                 'src/bsshader/bsbatchrenderer_alpha_pool.inl',
                 'src/bsshader/bsbatchrenderer_pass_list.inl'):
        target = sources / path
        target.parent.mkdir(exist_ok=True, parents=True)
        target.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'),
                          encoding='latin1')
    (OUT / 'alpha_bodies.inl').write_text(fixture(sources), encoding='latin1')
    native = ROOT / 'tools/x64'
    exe = OUT / 'alpha-groups.exe'
    subprocess.run([
        cl, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
        '/I' + str(OUT), '/I' + str(sources / 'src/bsshader'), '/I' + str(sources / 'include'),
        '/I' + str(ROOT / 'include'),
        '/I' + str(ROOT / 'src/bsshader'), '/I' + str(ROOT / 'src/bscore'), '/I' + str(native),
        str(native / 'batch_alpha_groups_smoke.cpp'), str(sources / CORE),
        str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
        '/Fe:' + str(exe), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
    ], cwd=OUT, env=env, check=True)
    if not is_native_image(exe, 'x86'):
        raise RuntimeError('Expected a Win32 alpha-group test executable')
    subprocess.run([exe], cwd=OUT, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
