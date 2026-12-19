"""Run the Win32 system utilities with real platform support and BSMain settings."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from build_native_modules import MODULE_BUILD, probe
from build_x64 import ROOT, find_msvc
from link_x64 import compile_allocator, compile_support, is_native_image, summarize


def check_layouts(cl, env, sources, out):
    header = sources / 'src/bssystemutilities/console/bsawardssystemutility_console_decls.h'
    source = header.read_text(encoding='latin1')
    probe_file = out / 'invalid_utility_layout.cpp'
    for original, wrong, message in (
            ('? 36 : 72', '? 40 : 72', 'DLC manager layout'),
            ('== 2 * sizeof(void*)', '== 3 * sizeof(void*)', 'awards list layout')):
        if source.count(original) != 1:
            raise RuntimeError('Missing layout guard: ' + message)
        probe_file.write_text(source.replace(original, wrong), encoding='latin1')
        result = subprocess.run([cl, '/nologo', '/std:c++17', '/Zs', '/I' + str(sources / 'include'),
                                 str(probe_file)], cwd=out, env=env, stdout=subprocess.PIPE,
                                stderr=subprocess.STDOUT, text=True, errors='replace')
        if not result.returncode or not any('C2338' in line and message in line
                                            for line in result.stdout.splitlines()):
            raise RuntimeError(f'Expected a layout failure for {message}: {result.stdout}')
    print('Win32: incorrect DLC manager and awards list sizes rejected')


def run(out):
    cl, env = find_msvc('x86')
    sources = MODULE_BUILD / 'sources'
    check_layouts(cl, env, sources, out)
    include = sources / 'include'
    support = [compile_allocator(cl, env, out, sources)]
    for name in ('fnv_native_content', 'fnv_native_steam', 'fnv_native_oei_io'):
        support.append(compile_support(cl, env, out, name, (include,), cxx=True,
                                       options=('/std:c++17', '/Zc:sizedDealloc-')))
    libraries = ['BSMain', 'BSSystemUtilities']
    side = probe(cl, env, MODULE_BUILD, libraries, extra_objects=support)
    # Filter only the utility import set. BSMain has other unrelated users.
    utility = summarize((MODULE_BUILD / 'BSSystemUtilities.log').read_text(errors='replace'))
    remaining = set(utility['unresolved']) & set(side['unresolved'])
    external = {'__imp__SteamApps', '__imp__SteamFriends', '__imp__SteamUtils'}
    if side['duplicate_definitions'] or remaining - external:
        raise RuntimeError(f"Utility binding failures: {remaining - external}, "
                           f"conflicts: {side['duplicate_definitions']}")
    print('Outstanding utility imports after native support:', ', '.join(sorted(remaining)) or 'none')

    image = out / 'utility-test.exe'
    subprocess.run([cl, '/nologo', '/std:c++17', '/EHsc', '/MT', '/Gy', '/Zc:sizedDealloc-',
                    '/I' + str(include), '/I' + str(out), '/DFNV_UTILITY_MODULE_TEST',
                    ROOT / 'tools/x64/system_utility_smoke.cpp', *support,
                    *(MODULE_BUILD / (m + '.lib') for m in libraries),
                    '/Fe:' + str(image), '/link', '/INCREMENTAL:NO', '/OPT:REF', '/MACHINE:X86',
                    'advapi32.lib', 'user32.lib'], cwd=out, env=env, check=True)
    if not is_native_image(image, 'x86'):
        raise RuntimeError('Not a Win32 utility test executable')
    subprocess.run([image], cwd=out, env=env, check=True, timeout=15)


if __name__ == '__main__':
    with TemporaryDirectory(prefix='utilities-', dir=MODULE_BUILD) as work:
        run(Path(work))
