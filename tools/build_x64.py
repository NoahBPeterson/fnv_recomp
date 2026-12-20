#!/usr/bin/env python3
"""Compile the build manifest to native Windows x86 or x64 COFF objects with MSVC."""

import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import sys

from x64_sources import prepare_tree, refresh_selected_tree
from x64_startup_files import uses_archive_stream_overlay
from x64_startup_memory import uses_native_allocator
from x64_startup_sdm import uses_native_sdm
from x64_startup_nistream import uses_native_nistream
from x64_startup_havok import uses_native_havok


ROOT = Path(__file__).resolve().parents[1]
COFF_AMD64 = 0x8664
COFF_MACHINES = {'x86': 0x014c, 'x64': COFF_AMD64}
TARGET = 'x86_64-pc-windows-msvc'
TARGETS = {'x86': 'i686-pc-windows-msvc', 'x64': TARGET}


def find_msvc(arch='x64'):
    setup_name = {'x64': 'vcvars64.bat', 'x86': 'vcvars32.bat'}[arch]
    if os.environ.get('VSCMD_ARG_TGT_ARCH') == arch and shutil.which('cl'):
        return shutil.which('cl'), os.environ.copy()

    installer = Path(os.environ.get('ProgramFiles(x86)', r'C:\Program Files (x86)'))
    vswhere = installer / 'Microsoft Visual Studio/Installer/vswhere.exe'
    if not vswhere.is_file():
        raise RuntimeError('Visual Studio Installer (vswhere) was not found.')
    result = subprocess.run(
        [str(vswhere), '-products', '*', '-latest', '-requires',
         'Microsoft.VisualStudio.Component.VC.Tools.x86.x64', '-property', 'installationPath'],
        check=True, capture_output=True, text=True,
    )
    installation = result.stdout.strip()
    if not installation:
        raise RuntimeError('Install the Visual Studio C++ x64 build tools and Windows SDK.')
    setup = Path(installation) / 'VC/Auxiliary/Build' / setup_name
    if not setup.is_file():
        raise RuntimeError(f'Visual Studio {arch} setup script is missing: {setup}')
    result = subprocess.run(
        f'cmd /d /s /c "call "{setup}" >nul && set"',
        check=True, capture_output=True, text=True, errors='replace',
    )
    env = dict(line.split('=', 1) for line in result.stdout.splitlines()
               if '=' in line and not line.startswith('='))
    compiler = shutil.which('cl', path=env.get('Path') or env.get('PATH') or '')
    if not compiler or env.get('VSCMD_ARG_TGT_ARCH') != arch:
        raise RuntimeError(f'Could not initialize the Visual Studio {arch} environment via {setup}.')
    return compiler, env


def is_native_coff(path, arch):
    expected = COFF_MACHINES[arch]
    with path.open('rb') as obj:
        header = obj.read(8)
    if len(header) != 8:
        return False
    signature, sections, version, machine = struct.unpack('<4H', header)
    if (signature, sections) == (0, 0xffff):
        return version >= 2 and machine == expected  # COFF bigobj
    return signature == expected and sections != 0


def is_amd64_coff(path):
    return is_native_coff(path, 'x64')


def compile_unit(index, unit, compiler, env, out, sources, syntax_only, arch='x64', trace_warnings=False):
    source = unit['source']
    identity = f'{index:04d}-{Path(source).stem}'
    obj = out / 'obj' / (identity + '.obj')
    log = out / 'logs' / (identity + '.log')
    # The old optimization and exception flags are for the x86 matching recipe.
    # Keep per-unit preprocessor definitions such as zlib's CRT symbol names.
    defines = [flag for flag in unit['flags'] if flag.startswith(('/D', '/U'))]
    command = [compiler, '/c', '/nologo', '/Od', '/MT', '/EHsc', '/Gy', '/bigobj', '/w',
               '/permissive', '/Zc:sizedDealloc-', '/I' + str(sources / 'include'),
               '/FI' + str(sources / 'include/fnv_x64.h'), *defines]
    # Both descriptors share NiExtraData's inline RTTI with the native registry.
    if source in ('src/gamebryo2.2/corelibs/nianimation/nitextkeyextradata.cpp',
                  'src/gamebryo2.2/corelibs/nimain/nistringextradata.cpp'):
        command.append('/std:c++17')
    if trace_warnings and source == 'src/fallout_shared/tesscriptfunctions.cpp':
        command.append('/DFNV_TRACE_WARNINGS=1')
    if source == 'src/fallout_shared/tesfile.cpp':
        command.append('/I' + str(ROOT / 'third_party/zlib-1.2.1'))
    if syntax_only:
        command.append('/Zs')
    else:
        obj.unlink(missing_ok=True)
        command.append('/Fo' + str(obj))
    result = subprocess.run([*command, str(sources / source)], cwd=sources, env=env, stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors='replace')

    error = None
    if result.returncode:
        error = f'compiler exited with code {result.returncode}'
    elif not syntax_only and (not obj.is_file() or not is_native_coff(obj, arch)):
        error = f'compiler did not produce a {arch} COFF object'
    if error:
        log.write_text(result.stdout, encoding='utf-8')
    else:
        log.unlink(missing_ok=True)
    return dict(index=index, source=source, error=error, log=str(log) if log.is_file() else None,
                object=str(obj) if not syntax_only and error is None else None)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--arch', choices=TARGETS, default='x64')
    parser.add_argument('--out', type=Path, help='Build output directory (default: out/<arch>)')
    parser.add_argument('--jobs', type=int, default=min(8, os.cpu_count() or 1), help='Parallel compiler jobs')
    parser.add_argument('--only', action='append', metavar='PATH_FRAGMENT', help='Select matching source paths')
    parser.add_argument('--archive-stream-units', action='store_true',
                        help='Compile stream and archive units plus all original copies of their inline helpers')
    parser.add_argument('--native-allocator-units', action='store_true',
                        help='Rebuild native memory callers and replace the x86 memory providers')
    parser.add_argument('--native-sdm-units', action='store_true',
                        help='Rebuild native Gamebryo system and serialized I/O callers')
    parser.add_argument('--native-nistream-units', action='store_true',
                        help='Rebuild users of the native NiStream factory registry')
    parser.add_argument('--native-havok-units', action='store_true',
                        help='Refresh typed Havok memory router and allocator callers')
    parser.add_argument('--reuse-sources', action='store_true',
                        help='Refresh selected units and headers in the existing sources under --out')
    parser.add_argument('--retry-failed', action='store_true', help='Select the failed entries in an existing report')
    parser.add_argument('--syntax-only', action='store_true', help='Check translation units without emitting objects')
    parser.add_argument('--trace-warnings', action='store_true',
                        help='Win32 only: send verified warning message templates to the debugger')
    args = parser.parse_args()
    if args.trace_warnings and args.arch != 'x86':
        parser.error('--trace-warnings requires --arch x86')
    selected_overlay = (args.archive_stream_units or args.native_allocator_units or args.native_sdm_units or
                        args.native_nistream_units or args.native_havok_units)
    selectors = sum(bool(arg) for arg in (args.only, args.retry_failed, selected_overlay))
    if selectors > 1:
        parser.error('choose only one partial-build selector')
    if args.reuse_sources and not selectors:
        parser.error('--reuse-sources requires a partial build')
    if args.jobs < 1:
        parser.error('--jobs must be at least one')
    if os.name != 'nt':
        parser.error('the native build requires Windows and Visual Studio 2022.')
    try:
        compiler, env = find_msvc(args.arch)
    except (RuntimeError, OSError, subprocess.CalledProcessError) as error:
        parser.error(str(error))

    recipe = json.loads((ROOT / 'build/units.json').read_text(encoding='utf-8'))
    units = [(index, unit) for index, unit in enumerate(recipe['units'], 1)
             if (not args.only or any(part.replace('\\', '/') in unit['source'] for part in args.only))
             and (not selected_overlay
                  or (args.archive_stream_units and uses_archive_stream_overlay(ROOT, unit['source']))
                  or (args.native_allocator_units and uses_native_allocator(ROOT, unit['source']))
                  or (args.native_sdm_units and uses_native_sdm(ROOT, unit['source']))
                  or (args.native_nistream_units and uses_native_nistream(ROOT, unit['source']))
                  or (args.native_havok_units and uses_native_havok(ROOT, unit['source'])))]
    if not units:
        parser.error('no translation units match --only')
    out = (args.out or ROOT / 'out' / args.arch).resolve()
    if any(out.is_relative_to(ROOT / path) for path in ('include', 'src', 'third_party')):
        parser.error('--out must be outside the source directories')
    sources = out / 'sources'
    report = out / 'report.json'
    target = TARGETS[args.arch]
    if report.is_file() and json.loads(report.read_bytes()).get('target') != target:
        parser.error(f'--out already contains a different architecture; choose a separate {args.arch} directory')
    if args.retry_failed:
        if args.only:
            parser.error('--retry-failed and --only are mutually exclusive')
        if not report.is_file():
            parser.error('--retry-failed needs a previous report in --out')
        previous = json.loads(report.read_text(encoding='utf-8'))
        failed = {(result['index'], result['source']) for result in previous['results'] if result['error']}
        units = [entry for entry in units if (entry[0], entry[1]['source']) in failed]
        if not units:
            parser.error('there are no failed entries in the previous report')
    (out / 'logs').mkdir(parents=True, exist_ok=True)
    if not args.syntax_only:
        (out / 'obj').mkdir(exist_ok=True)

    print(f'{target}: {len(units)} units, {args.jobs} jobs, {compiler}', flush=True)
    if args.reuse_sources:
        try:
            refresh_selected_tree(ROOT, sources, (unit['source'] for _, unit in units), args.arch)
        except ValueError as error:
            parser.error(str(error))
    else:
        prepare_tree(ROOT, sources, args.arch)
    results = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        def build(entry):
            index, unit = entry
            return compile_unit(index, unit, compiler, env, out, sources, args.syntax_only, args.arch, args.trace_warnings)

        for result in pool.map(build, units):
            results.append(result)
            if len(results) % 100 == 0:
                print(f'{len(results)}/{len(units)} units processed', flush=True)

    failures = [result for result in results if result['error']]
    summary = dict(target=target, syntax_only=args.syntax_only, trace_warnings=args.trace_warnings, units=len(results),
                   passed=len(results) - len(failures), failed=len(failures), results=results)
    if args.retry_failed:
        report = out / 'retry.json'
    report.write_text(json.dumps(summary, indent=2) + '\n', encoding='utf-8')
    action = 'syntax checked' if args.syntax_only else f'compiled to {args.arch} COFF'
    print(f'{summary["passed"]}/{summary["units"]} units {action}, {len(failures)} failed. Report: {report}')
    for failure in failures[:12]:
        print(f'{failure["source"]}: {failure["error"]} ({failure["log"]})', file=sys.stderr)
    return int(bool(failures))


if __name__ == '__main__':
    raise SystemExit(main())
