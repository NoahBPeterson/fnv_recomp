#!/usr/bin/env python3
"""Check the Win32 NiShaderConstantMap base table and the production libraries."""

import struct
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

from build_niobject import BUILD
from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native
from x64_frontier import I386, Object


def check_table(path):
    obj = Object(path)
    if obj.machine != I386:
        raise ValueError(f'Not Win32: {path}')
    table, = [s for s in obj.symbols if s and s.section > 0 and s.name == '??_7NiShaderConstantMap@@6B@']
    slots = {offset - table.value: t.name for offset, t in obj.references(table.section)}
    # MSVC references ??_E through a weak COFF external whose auxiliary
    # record points to the emitted scalar deleting destructor (??_G).
    slot0, = [t for offset, t in obj.references(table.section) if offset == table.value]
    if slot0.storage == 105:
        big = obj.data[:4] == b'\0\0\xff\xff'
        start, = struct.unpack_from('<I', obj.data, 48 if big else 8)
        offset = start + (obj.symbols.index(slot0) + 1) * (20 if big else 18)
        fallback, kind = struct.unpack_from('<II', obj.data, offset)
        if kind not in (1, 3) or obj.symbols[fallback].section <= 0:
            raise AssertionError('Missing compiled destructor fallback')
        slots[0] = obj.symbols[fallback].name
    expected = ['??_GNiShaderConstantMap@@', '?DeleteThis@NiRefObject@@',
                '?SetConstant@NiShaderConstantMap@@']
    expected.extend(f'?vf0{i}@NiShaderConstantMap@@' for i in range(3, 9))
    expected.append('?ResetShaderConstantMap@NiShaderConstantMap@@')
    for slot, prefix in enumerate(expected):
        if not slots.get(4 * slot, '').startswith(prefix):
            raise AssertionError((path, slot, slots.get(4 * slot), prefix))


def run():
    headers = BUILD / 'sources/include'
    for name in ('NiShaderConstantMap.h', 'NiShaderConstantMapBase.inl'):
        if (headers / name).read_text(encoding='latin1') != native('include/' + name):
            raise RuntimeError(f'Rebuild providers; stale {name}')
    check_table(BUILD / 'obj/NiShaderConstantMapBase.obj')
    libs = [str(BUILD / (n + '.lib')) for n in ('NiShaderConstantMapBase', 'NiRefObject', 'NiMemObject')]
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='fnv-constant-base-') as tmp:
        env.update(TEMP=tmp, TMP=tmp)
        for opt in ('Od', 'O2'):
            exe = Path(tmp) / ('map_' + opt + '.exe')
            subprocess.run([
                cl, '/nologo', '/MT', '/' + opt, '/EHsc', '/std:c++17', '/UNDEBUG', '/Zc:sizedDealloc-',
                '/FI' + str(headers / 'fnv_x64.h'), '/I' + str(headers),
                str(ROOT / 'tools/x64/shader_constant_base_smoke.cpp'), *libs, '/Fe:' + str(exe),
                '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
            ], cwd=tmp, env=env, check=True)
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 constant-map test')
            subprocess.run([exe], cwd=tmp, env=env, check=True, timeout=15)


if __name__ == '__main__':
    run()
