#!/usr/bin/env python3
"""CPU-only Win32 BSShaderAccumulator lifetime with recording renderer/query endpoints."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_audio_core import selected_bodies
from x64_sources import port_source


ACCUM = 'src/bsshader/bsshaderaccumulator.cpp'
HEADER = 'include/BSShaderAccumulator.h'
BATCH = 'src/bsshader/bsbatchrenderer.cpp'
SHADER = 'src/bsshader/bsshaderproperty.cpp'
CORE = 'src/bscore/bslist_h_unit.cpp'


def fixture(sources):
    def part(path, start, stop):
        text = (sources / path).read_text(encoding='latin1')
        first = text.index(start)
        return text[first:text.index(stop, first)]

    # Include the real fields and CPU logic, without pulling in the unrelated
    # virtual renderer tree. The NiAlphaAccumulator base is tested separately.
    return '\n'.join((
        'class BSShaderManager { public:',
        part('include/BSShaderManager.h', '    enum BATCHRENDERER_CREATION_MODE', '    enum RenderPassType'),
        '};',
        part('include/BSShaderProperty.h', 'class BSShaderProperty::ShaderPassEntry\n', '// A property'),
        part('src/bsshader/bsshaderproperty_decls.h', 'struct BSShaderPropertyLightSlot\n', '\n};') + '\n};',
        'class BSShaderAccumulator : public NiAlphaAccumulator { public:',
        part(HEADER, '    bool AddShared(', '    virtual void FinishAccumulatingPreResolveDepth'),
        part(HEADER, '    enum etAccumulationMode', '    void SetShadowLight('),
        part(HEADER, '    void ClearAllBoundVolumes();', '\n'),
        part(HEADER, '    void ClearAllQueries();', '\n'),
        part(HEADER, '    void ClearSunQueries();', '\n'),
        part(HEADER, '    etAccumulationMode eAccumulationMode;', '\n};') + '\n};',
        part(ACCUM, 'thread_local unsigned BSBatchRendererIndex =', '\n'),
        part(ACCUM, 'class ReferenceVolume\n', '\n};') + '\n};',
        part(ACCUM, 'static_assert(sizeof(CRITICAL_SECTION)', '#include "accumulator_rooms.inl"'),
        '#include "accumulator_rooms.inl"',
        '#include "bsbatchrenderer_pass_list.inl"',
        selected_bodies(sources, {
            BATCH: ('void* BSInstanceRendering::operator new(', 'void BSInstanceRendering::operator delete(',
                    'BSInstanceRendering::BSInstanceRendering()', 'BSInstanceRendering::~BSInstanceRendering()'),
            SHADER: ('BSShaderProperty::ShaderPassEntry::ShaderPassEntry(',
                     'void BSShaderProperty::ShaderPassEntry::ReleaseStorage()'),
            ACCUM: ('static void ReleaseVolumeNode(', 'void BSShaderAccumulator::ClearAllBoundVolumes()',
                    'void BSShaderAccumulator::ClearSunQueries()', 'void BSShaderAccumulator::ClearAllQueries()',
                    'BSShaderAccumulator::BSShaderAccumulator(', 'BSShaderAccumulator::~BSShaderAccumulator()'),
        }),
    ))


def run():
    compiler, env = find_msvc('x86')
    native = ROOT / 'tools/x64'
    (ROOT / 'out').mkdir(exist_ok=True)
    with TemporaryDirectory(prefix='fnv-accum-life-', dir=ROOT / 'out') as folder:
        out = Path(folder)
        env.update(TMP=folder, TEMP=folder)
        sources = out / 'fixture'
        for path in (ACCUM, HEADER, BATCH, SHADER, CORE, 'src/bsshader/bsshaderproperty_decls.h',
                     'src/bsshader/accumulator_rooms.inl', 'src/bsshader/bsbatchrenderer_pass_list.inl',
                     'src/bsshader/imagespaceeffectparam.h',
                     'include/BSShaderManager.h', 'include/BSShaderProperty.h', 'include/BSBatchPassList.h',
                     'include/NiPointer.h', 'include/NiTPointerAllocator.h', 'include/NiFixedString.h',
                     'include/NiGlobalStringTable.h', 'include/NiTPointerMap.h', 'include/NiTMap.h',
                     'include/NiTMapBase.h', 'include/NiTMapItem.h', 'include/NiTMapIteration.inl',
                     'include/NiTMapStorage.inl', 'include/NiTMapMutation.inl', 'include/NiTMapLookup.inl', 'include/NiLayoutCheck.h', 'include/NiTPointerList.h',
                     'include/NiTPointerListBase.h', 'include/NiTListBase.h', 'include/NiTListItem.h'):
            target = sources / path
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_text(port_source((ROOT / path).read_text(encoding='latin1'), path, 'x86'),
                              encoding='latin1')
        (out / 'accumulator_bodies.inl').write_text(fixture(sources), encoding='latin1')
        queries = (native / 'shader_queries_smoke.cpp').read_text(encoding='latin1')
        start = queries.index('struct Query final : IDirect3DQuery9')
        (out / 'recording_query.inl').write_text(queries[start:queries.index('\n};', start) + 3],
                                                encoding='latin1')
        image = out / 'accumulator_lifetime.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
            '/I' + str(out), '/I' + str(sources / 'src/bsshader'), '/I' + str(sources / 'include'),
            '/I' + str(ROOT / 'include'), '/I' + str(ROOT / 'src/bsshader'),
            '/I' + str(ROOT / 'src/bscore'), '/I' + str(native),
            str(native / 'shader_accumulator_lifetime_smoke.cpp'), str(sources / CORE),
            str(native / 'fnv_native_allocator.cpp'), str(native / 'fnv_native_global_new.cpp'),
            '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/MACHINE:X86',
        ], cwd=out, env=env, check=True)
        if not is_native_image(image, 'x86'):
            raise RuntimeError('Expected a Win32 shader accumulator test')
        subprocess.run([image], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    run()
