#!/usr/bin/env python3
"""Win32 CPU-only regression for the NiAccumulator base classes and their clone maps."""

from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from test_audio_core import selected_bodies
from x64_sources import prepare_selected_tree


NIMAIN = 'src/gamebryo2.2/corelibs/nimain/'


def main():
    compiler, env = find_msvc('x86')
    native = ROOT / 'tools/x64'
    paths = [NIMAIN + name + '.cpp' for name in
             ('niaccumulator', 'nibacktofrontaccumulator', 'nialphaaccumulator', 'niviewerstrings',
              'nibound', 'nipoint3', 'console/nipoint3_h_unit', 'niavobject', 'bsdismemberskininstance')]
    with TemporaryDirectory(prefix='fnv-accumulator-') as folder:
        out = Path(folder)
        prepare_selected_tree(ROOT, out, paths, 'x86')
        bounds = selected_bodies(out, {'include/NiWorldBounds.inl': (
            'NiBound& NiAVObject::GetBoundingVolume()',
            'const NiBound& NiAVObject::GetBoundingVolume() const',
            'const NiBound& NiAVObject::NiAVObject_GetWorldBound() const',
        )})
        (out / 'world_bounds.inl').write_text(bounds, encoding='latin1')
        # Use the actual copy and attachment operations without pulling in
        # the graphics device, stream loader or the rest of the scene graph.
        clone = selected_bodies(native, {'fnv_native_objectnet_stream.inl': ('void NiObjectNET::CopyMemberData(',)})
        handles = selected_bodies(native, {
            'fnv_native_scene_handles.inl': ('void NiObjectNET::SetName(',),
            'fnv_native_objectnet_postlink.inl': ('std::recursive_mutex& ExtraDataLock(',
                                                 'void NiObjectNET::DeleteExtraData(',
                                                 'bool NiObjectNET::RemoveExtraDataAt('),
            'fnv_native_objectnet_stream.inl': ('bool NiObjectNET::SetExtraDataSize(',
                                               'bool NiObjectNET::InsertExtraData(',
                                               'bool NiObjectNET::AddExtraData(NiExtraData*'),
        })
        assign = selected_bodies(native, {'fnv_native_nistream_strings.cpp': ('void AssignFixedString(',)})
        extra = (native / 'fnv_native_extradata.cpp').read_text(encoding='latin1')
        set_name, = (line for line in extra.splitlines() if line.startswith('void NiExtraData::SetName('))
        (out / 'clone_bodies.inl').write_text(
            f'namespace FnvNif {{\n{assign}\n}}\n{set_name}\n{handles}\n{clone}\n', encoding='latin1')
        # The matching alpha unit also contains unrelated animation functions.
        # Keep its actual accumulator methods and all their layout checks.
        alpha = (out / NIMAIN / 'nialphaaccumulator.cpp').read_text(encoding='latin1')
        for start, stop in [('extern float DAT_01096b8c;', '// @fnv 0x00a9b510'),
                            ('void* __cdecl Object_DispatchCommandFour(', '// 0x00a9b850 and'),
                            ('void NiKeyBasedInterpolator_LinkObject();', '// The PC stream thunks')]:
            alpha = alpha[:alpha.index(start)] + alpha[alpha.index(stop):]
        (out / NIMAIN / 'alpha_bodies.inl').write_text(alpha, encoding='latin1')
        # Only descriptor identity is under test here. LinkObject and the
        # skin/bone link stream are exercised by the full scene test.
        skin = (out / NIMAIN / 'bsdismemberskininstance.cpp').read_text(encoding='latin1')
        rtti = skin[:skin.index('// @fnv 0x00a6c670')]
        (out / NIMAIN / 'skin_rtti.inl').write_text(rtti, encoding='latin1')
        smoke = out / 'ni_accumulator_smoke.cpp'
        shutil.copyfile(native / smoke.name, smoke)
        subprocess.run([compiler, '/nologo', '/MT', '/EHsc', '/Gy', '/std:c++17', '/O2',
                        '/I' + str(out / 'include'), '/I' + str(out / NIMAIN), '/I' + str(native),
                        str(smoke), str(out / NIMAIN / 'nipoint3.cpp'),
                        str(out / NIMAIN / 'console/nipoint3_h_unit.cpp'), str(native / 'fnv_native_allocator.cpp'),
                        '/Fe:accumulator.exe', '/link', '/MACHINE:X86', '/INCREMENTAL:NO'],
                       cwd=out, env=env, check=True)
        subprocess.run([out / 'accumulator.exe'], cwd=out, env=env, check=True, timeout=20)


if __name__ == '__main__':
    main()
