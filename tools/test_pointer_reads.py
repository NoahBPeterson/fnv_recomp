"""Link a borrowed NiPointer reader against a separate Win32 owner."""
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_x64 import ROOT, find_msvc
from link_x64 import is_native_image


def run():
    cl, env = find_msvc('x86')
    with TemporaryDirectory(prefix='pointer-reads-') as folder:
        out = Path(folder)
        source = ROOT / 'tools/x64/pointer_reads_smoke.cpp'
        for optimize in ('/Od', '/O2'):
            args = [cl, '/nologo', '/MT', '/EHsc', '/std:c++17', optimize,
                    '/I' + str(ROOT / 'include'), str(source)]
            subprocess.run([*args, '/DTEST_READ_ONLY', '/c', '/Foreader.obj'],
                           cwd=out, env=env, check=True)
            subprocess.run([*args, 'reader.obj', '/Fereads.exe', '/link', '/INCREMENTAL:NO', '/MACHINE:X86'],
                           cwd=out, env=env, check=True)
            exe = out / 'reads.exe'
            if not is_native_image(exe, 'x86'):
                raise RuntimeError('Expected a Win32 test image')
            subprocess.run([exe], cwd=out, env=env, check=True, timeout=15)
            print(f'Win32 {optimize}: null, replacement, borrowed reads and ownership passed')


if __name__ == '__main__':
    run()
