"""Visual Studio entry point for the manifest-based Win32 and x64 builds."""

import argparse
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys

from build_x64 import ROOT, TARGETS
from link_x64 import FFMPEG_COMPONENTS, is_native_image


def output_path(arch):
    # No user-supplied deletion targets. Resolve both levels to reject junctions
    # or symlinks that would redirect Clean outside this one solution's output.
    expected = ROOT / 'out' / f'vs-{arch}'
    if expected.resolve() != expected:
        raise ValueError(f'Visual Studio output is redirected: {expected}')
    return expected


def clear_files(out, relatives):
    for name in relatives:
        path = out / name
        if path.resolve() != path:
            raise ValueError(f'Visual Studio output is redirected: {path}')
        path.unlink(missing_ok=True)


def build_key(trace_warnings=False):
    """Conservatively rebuild when source/overlay inputs change, not on every F7."""
    paths = [ROOT / 'build/units.json', *ROOT.joinpath('tools').glob('*.py')]
    for directory in ('include', 'src', 'third_party', 'tools/x64'):
        paths.extend(p for p in ROOT.joinpath(directory).rglob('*') if p.is_file())
    digest = sha256()
    if trace_warnings:
        digest.update(b'FNV_TRACE_WARNINGS=1\n')
    for path in sorted(set(paths)):
        info = path.stat()
        digest.update(f'{path.relative_to(ROOT).as_posix()}\0{info.st_size}\0{info.st_mtime_ns}\n'.encode('utf-8'))
    return digest.hexdigest()


def run_tool(script, args):
    return subprocess.run([sys.executable, '-B', '-u', str(ROOT / 'tools' / script), *map(str, args)],
                          cwd=ROOT, check=False).returncode


def show_diagnostics(path, pattern, limit=20):
    if not path or not Path(path).is_file():
        return
    with Path(path).open(encoding='utf-8', errors='replace') as lines:
        count = 0
        for line in lines:
            # Only diagnostics, so Visual Studio's Error List is useful even
            # when the strict link writes tens of thousands of lines.
            if pattern.search(line):
                print(line.rstrip(), flush=True)
                count += 1
                if count >= limit:
                    break


def build_objects(out, rebuild, jobs, arch, trace_warnings=False):
    objects = out / 'objects'
    report = objects / 'report.json'
    stamp = out / 'compile.ok'
    key = build_key(trace_warnings)
    if not rebuild and stamp.is_file() and report.is_file() and stamp.read_text().strip() == key:
        data = json.loads(report.read_bytes())
        if data['target'] == TARGETS[arch] and not data['syntax_only'] and not data['failed'] and all(
            row['object'] and Path(row['object']).is_file() for row in data['results']
        ):
            print(f'Using current Visual Studio {arch} objects.', flush=True)
            return objects
    clear_files(out, ('compile.ok', 'objects/report.json'))
    options = ['--arch', arch, '--out', objects, '--jobs', jobs]
    if trace_warnings:
        options.append('--trace-warnings')
    status = run_tool('build_x64.py', options)
    if status:
        if report.is_file():
            report_data = json.loads(report.read_bytes())
            for row in [result for result in report_data['results'] if result['error']][:12]:
                show_diagnostics(row['log'], re.compile(r'\b(?:fatal )?error C\d+:'))
        raise ValueError(f'{arch} object build failed; see {report}')
    if build_key(trace_warnings) == key:
        stamp.write_text(key + '\n', encoding='ascii')
    else:
        print('Source files changed during compilation; the next build will recompile them.', flush=True)
    return objects


def find_ffmpeg(explicit, arch):
    if explicit is not None:
        return explicit.resolve()
    installed = os.environ.get('VCPKG_INSTALLED_DIR')
    vcpkg = os.environ.get('VCPKG_ROOT')
    triplet = arch + '-windows'
    candidates = [Path(installed) / triplet] if installed else []
    if vcpkg:
        candidates.append(Path(vcpkg) / 'installed' / triplet)
    candidates.append(Path('C:/vcpkg/installed') / triplet)
    return next((path.resolve() for path in candidates
                 if all((path / 'lib' / (name + '.lib')).is_file() for name in FFMPEG_COMPONENTS)), None)


def load_baseline(path, arch):
    path = path.resolve()
    data = json.loads(path.read_bytes())
    entry = '_WinMain@16' if arch == 'x86' else 'WinMain'
    if data.get('target') != TARGETS[arch] or data.get('root') != entry or 'port_stubs' in data:
        raise ValueError(f'not a strict {arch} game link report: {path}')
    objects = Path(data['build_report']).resolve()
    if objects.name != 'report.json':
        raise ValueError(f'invalid full object report path: {objects}')
    overrides = [Path(item).resolve() for item in data['override_reports']]
    if any(not item.is_file() for item in [objects, *overrides]):
        raise ValueError('the selected baseline no longer has all its object reports; build from source instead')
    print(f'Using existing build and overrides from {path}; source changes will not be rebuilt.', flush=True)
    return objects.parent, overrides


def link_game(out, build, overrides, ffmpeg, arch, *, probe=False):
    link = out / 'link'
    args = ['--arch', arch, '--build', build, '--out', link]
    if probe:
        args.append('--decomp-probe')
        link = link / 'decomp-probe'
    for override in overrides:
        args.extend(('--override', override))
    if ffmpeg:
        args.extend(('--ffmpeg', ffmpeg))
    else:
        print(f'No shared {arch} FFmpeg SDK found; movie decoder references will remain unresolved.', flush=True)
    status = run_tool('link_x64.py', args)
    report = link / 'report.json'
    if status or not report.is_file():
        show_diagnostics(link / 'link.log', re.compile(r'\berror LNK\d+:'))
        kind = 'Win32 decomp probe' if probe else 'strict game link'
        raise ValueError(f'{kind} failed; see {link / "link.log" if report.is_file() else link}')
    result = json.loads(report.read_bytes())
    if probe:
        if not result.get('probe_linked') or not result.get('port_stubs') or result.get('image'):
            raise ValueError('invalid Win32 decomp probe result')
        print(f'Win32 decomp probe linked with temporary stubs. No game executable. See {report}')
        return
    game = link / f'FalloutNV-{arch}.exe'
    if not result.get('image') or Path(result['image']).resolve() != game or not is_native_image(game, arch):
        raise ValueError(f'strict game link did not produce a {arch} executable')
    # Stage only the validated native imports alongside the new executable.
    # The installed game and the shared SDK are never modified.
    for name in result.get('ffmpeg_runtime', ()):
        library = Path(name)
        target = link / library.name
        if target.resolve() != target or not is_native_image(library, arch, dll=True):
            raise ValueError(f'invalid FFmpeg runtime from link report: {library}')
        shutil.copy2(library, target)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('mode', choices=('objects', 'game', 'probe', 'clean', 'clean-probe'))
    parser.add_argument('--arch', choices=TARGETS, default='x64')
    parser.add_argument('--jobs', type=int, default=min(8, os.cpu_count() or 1))
    parser.add_argument('--ffmpeg', type=Path)
    parser.add_argument('--link-baseline', type=Path, help='Reuse the object reports named by an existing strict link report')
    parser.add_argument('--trace-warnings', action='store_true', help='Opt into Win32 warning output in the debugger')
    parser.add_argument('--rebuild', action='store_true')
    args = parser.parse_args()
    if args.trace_warnings and args.arch != 'x86':
        parser.error('--trace-warnings requires --arch x86')
    if args.trace_warnings and args.link_baseline and not args.rebuild:
        parser.error('warning tracing needs a source build; use --rebuild or remove --link-baseline')
    if args.mode in ('probe', 'clean-probe') and args.arch != 'x86':
        parser.error('the decomp probe requires --arch x86')
    try:
        if args.jobs < 1:
            raise ValueError('--jobs must be at least one')
        out = output_path(args.arch)
        image = f'link/FalloutNV-{args.arch}.exe'
        if args.mode in ('probe', 'clean-probe'):
            clear_files(out, ('link/decomp-probe/report.json', 'link/decomp-probe/link.log'))
            if args.mode == 'clean-probe':
                return 0
        if args.mode == 'clean':
            clear_files(out, ('compile.ok', image, 'link/report.json'))
            print('Invalidated Visual Studio build outputs. Logs and objects are retained for inspection.')
            return 0
        if args.mode == 'game':
            # Never leave a previous game output available for F5 after a new failure.
            clear_files(out, (image, 'link/report.json', 'link/link.log'))
        out.mkdir(parents=True, exist_ok=True)
        if args.mode in ('game', 'probe') and args.link_baseline and not args.rebuild:
            build, overrides = load_baseline(args.link_baseline, args.arch)
        else:
            build, overrides = build_objects(out, args.rebuild, args.jobs, args.arch, args.trace_warnings), []
        if args.mode in ('game', 'probe'):
            link_game(out, build, overrides, find_ffmpeg(args.ffmpeg, args.arch), args.arch, probe=args.mode == 'probe')
        return 0
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f'FalloutNV-{args.arch} : error FNV0001: {error}', file=sys.stderr, flush=True)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
