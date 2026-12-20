#!/usr/bin/env python3
"""Exercise production Win32 map lookup, slot assignment, compaction and removal."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import RENDERER, section, native
from build_native_modules import MODULE_BUILD


def run():
    cl, env = find_msvc('x86')
    src = RENDERER + 'nid3dshaderconstantmap.cpp'
    bodies = '\n'.join((
        section('src/gamebryo2.2/corelibs/nisystem/console/nisystem.cpp', 'int NiStricmp('),
        section(src, 'static unsigned int FindShaderEntryIndex('),
        section(src, 'NiShaderConstantMapEntry* NiD3DShaderConstantMap::GetEntry('),
        section(src, 'NiShaderConstantMapEntry* NiD3DShaderConstantMap::GetEntryAtIndex('),
        section(src, 'unsigned int NiD3DShaderConstantMap::LookupSequenceByKey('),
        section(src, '__forceinline void NiShaderConstantMapEntry::IncRefCount(',
                'template <class T> __declspec(nothrow) __forceinline NiPointer<T>& NiPointer<T>::operator=('),
        section(src, 'template<> void NiShaderEntryArray::SetAt('),
        section(src, 'void __stdcall CompactEnabledEntries(NiShaderEntryArray* entries)'),
        section(src, 'void NiD3DShaderConstantMap::ResetShaderConstantMap('),
        section(src, 'unsigned int NiD3DShaderConstantMap::RemoveEntry('),
    ))
    with TemporaryDirectory(prefix='fnv-map-lookup-') as tmp:
        out = Path(tmp)
        env.update(TEMP=tmp, TMP=tmp)
        headers = MODULE_BUILD / 'sources/include'
        for name in ('NiD3DShaderConstantMap.h', 'NiStringCompare.h', 'NiShaderConstantMapEntry.h',
                     'NiShaderEntryArray.h', 'NiTObjectArray.h', 'NiShaderConstantRelease.h',
                     'NiShaderConstantMap.h', 'NiTArray.h'):
            if (headers / name).read_text(encoding='latin1') != native('include/' + name):
                raise RuntimeError('Stale Win32 shader input: ' + name)
        (out / 'constant_lookup.inl').write_text(bodies, encoding='latin1')
        for opt in ('Od', 'O2'):
            exe = out / ('lookup_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + tmp, '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_constant_lookup_smoke.cpp'), '/Fe:' + str(exe),
                '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 map test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
