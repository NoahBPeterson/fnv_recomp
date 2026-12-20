#!/usr/bin/env python3
"""Exercise Win32 accumulator ownership without constructing the D3D scene."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import time

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image
from test_pass_pool import native, section


MANAGER = 'src/bsshader/bsshadermanager.cpp'
RENDERER = 'src/bsshader/bsfadenode.cpp'


def fixture():
    # Preserve both accessors' declarations and the renderer's actual member.
    # The slot must be defined after the smoke test's exit observer.
    return '\n'.join((
        'class BSShaderManager { public:',
        section('include/BSShaderManager.h', '    static BSShaderAccumulator* GetAccumulator()',
                '    static void SetAccumulator(', end=';'),
        '};',
        'class NiRenderer : public NiRefObject { public:',
        section('include/NiRenderer.h', '    NiAccumulator* GetAccumulator() const',
                '    NiAccumulator* m_spAccum;', end=';'),
        '};',
        section(MANAGER, 'template <class T> inline NiPointer<T>::~NiPointer()'),
        section(MANAGER, 'template <> inline NiPointer<BSShaderAccumulator>::NiPointer()',
                'void BSShaderManager::SetAccumulator('),
        section(RENDERER, 'NiAccumulator* NiRenderer::GetAccumulator() const'),
        section(RENDERER, 'void NiRenderer::SetAccumulator('),
    ))


def main():
    compiler, env = find_msvc('x86')
    runtime = ROOT / 'tools/x64'
    (ROOT / 'out').mkdir(exist_ok=True)
    with TemporaryDirectory(prefix='fnv-active-accum-', dir=ROOT / 'out') as folder:
        out = Path(folder)
        env.update(TEMP=folder, TMP=folder)
        for name in ('NiPointer.h', 'NiRefObject.h', 'NiMemObject.h', 'NiFixedString.h', 'NiGlobalStringTable.h'):
            (out / name).write_text(native('include/' + name), encoding='latin1')
        (out / 'active_accumulator.inl').write_text(fixture(), encoding='latin1')
        exe = out / 'active_accumulator.exe'
        subprocess.run([
            compiler, '/nologo', '/MT', '/EHsc', '/std:c++17', '/Zc:sizedDealloc-', '/O2',
            '/I' + folder, '/I' + str(ROOT / 'include'), '/I' + str(runtime),
            str(runtime / 'active_accumulator_smoke.cpp'), str(runtime / 'fnv_native_allocator.cpp'),
            '/Fe:' + str(exe), '/link', '/MACHINE:X86', '/INCREMENTAL:NO',
        ], cwd=out, env=env, check=True)
        if not is_native_image(exe, 'x86'):
            raise RuntimeError('Expected Win32 active accumulator test')
        try:
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=20)
        finally:
            # Windows may briefly retain the transient executable after exit.
            for attempt in range(21):
                try:
                    exe.unlink()
                    break
                except PermissionError as error:
                    if error.winerror != 32 or attempt == 20:
                        raise
                    time.sleep(0.1)


if __name__ == '__main__':
    main()
