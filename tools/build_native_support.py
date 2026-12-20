#!/usr/bin/env python3
"""Probe Win32 file-loading, Havok memory and scene support against the current BS + Ni build."""

import argparse
from hashlib import sha256
import json
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory

from build_native_modules import MODULE_BUILD, MODULES, archive, probe, probe_log
from build_niobject import BUILD as NI_BUILD, PROVIDERS, SCENE_CONSUMERS
from build_x64 import ROOT, compile_unit, find_msvc
from link_x64 import compile_archive_io, compile_native_loading, compile_support, summarize


BUILD = MODULE_BUILD.parent / 'support-x86'
BASE = MODULES + tuple(PROVIDERS)
ROOTS = {**dict.fromkeys(MODULES, MODULE_BUILD), **dict.fromkeys(PROVIDERS, NI_BUILD)}


def inputs():
    # Require completed, matching builds. A partially refreshed set of libraries
    # must not be compared with the previous provider run's counts.
    reports = [MODULE_BUILD / 'module-link.json', NI_BUILD / (BASE[-1].lower() + '-link.json')]
    libraries = {name: root / (name + '.lib') for name, root in ROOTS.items()}
    if not all(p.is_file() for p in [*libraries.values(), *reports]):
        raise RuntimeError('Run tools/build_native_modules.py and tools/build_niobject.py first')
    for report, names in zip(reports, (MODULES, BASE)):
        if any(libraries[n].stat().st_mtime_ns > report.stat().st_mtime_ns for n in names):
            raise RuntimeError(f'Libraries changed since {report}; rebuild the modules and providers')
    last = json.loads(reports[-1].read_bytes())
    if tuple(last['baseline']) != BASE[:-1] or last['source'] != PROVIDERS[BASE[-1]]:
        raise RuntimeError('Provider list changed; rerun tools/build_niobject.py')
    return {name: sha256(path.read_bytes()).hexdigest() for name, path in libraries.items()}


def compile_zlib(cl, env, sources):
    # Preserve the manifest's per-file CRT defines and use the game's zlib,
    # never the host installation. Stage only the unmodified third-party tree.
    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    folder = 'third_party/zlib-1.2.1'
    objects = [compile_support(cl, env, BUILD, 'zlib_memory')]
    with TemporaryDirectory(dir=BUILD) as work:
        vendor = Path(work)
        (vendor / 'include').mkdir()
        shutil.copy2(sources / 'include/fnv_x64.h', vendor / 'include')
        shutil.copytree(ROOT / folder, vendor / folder)
        for index, unit in enumerate(units, 1):
            if unit['source'].startswith(folder + '/'):
                row = compile_unit(index, unit, cl, env, BUILD, vendor, False, 'x86')
                if row['error']:
                    raise RuntimeError(f"{row['error']}: {row['log']}")
                objects.append(Path(row['object']))
    if len(objects) == 1:
        raise RuntimeError('No zlib units found in the game manifest')
    return objects


def compile_scene(cl, env):
    # Use the same generated headers as the consumer objects and the
    # standalone runtime test. The BS sources can predate new scene types.
    sources = NI_BUILD / 'sources'
    # Match link_x64.compile_native_nistream. The modular link already has
    # native stream-group and scene-handle definitions in its Ni archives.
    if not {'NiStreamGroup', 'NiHandles', 'NiObjectNETEquality'}.issubset(PROVIDERS):
        raise RuntimeError('Scene requires separate stream, handle and equality providers')
    units = json.loads((ROOT / 'build/units.json').read_bytes())['units']
    consumers = []
    for name, members in SCENE_CONSUMERS.items():
        for source in members if isinstance(members, list) else [members]:
            if source.endswith('.inl'):
                obj = NI_BUILD / 'obj' / (Path(source).stem + '.obj')
            else:
                index, = [i for i, u in enumerate(units, 1) if u['source'] == source]
                obj = NI_BUILD / 'obj' / f'{index:04d}-{Path(source).stem}.obj'
            if not obj.is_file() or (NI_BUILD / 'sources' / source).read_bytes() != (ROOT / source).read_bytes():
                raise RuntimeError(f'Rebuild the Gamebryo libraries before probing {name}')
            consumers.append(obj)
    return consumers + [compile_support(cl, env, BUILD, name, (sources / 'include',), cxx=True,
                            defines=('FNV_SEPARATE_SCENE_PROVIDERS',),
                            options=('/std:c++17', '/FI' + str(ROOT / 'tools/x64/fnv_x64.h'),
                                     '/Zc:sizedDealloc-', '/O2', '/wd4099', '/wd4201'))
            for name in ('fnv_native_nistream', 'fnv_native_nistream_strings', 'fnv_native_extradata',
                         'fnv_native_nistream_load', 'fnv_native_bsstream', 'fnv_native_scene_stream',
                         'fnv_native_packed_collision', 'fnv_native_dx9_skin')]


def build_support(cl, env):
    sources = MODULE_BUILD / 'sources'
    includes = (sources / 'include',)
    opts = ('/std:c++17', '/Zc:sizedDealloc-')
    io = compile_archive_io(cl, env, BUILD, sources)
    oei = compile_support(cl, env, BUILD, 'fnv_native_oei_io', includes, cxx=True, options=(*opts, '/O2'))
    loading = {obj.stem: obj for obj in compile_native_loading(cl, env, BUILD, sources)}
    # The animation loader (queued_kf) belongs to a later NIF/TES probe.
    files = [loading['fnv_native_' + n] for n in ('queued_files', 'world_loading', 'model_loader')]
    memory = compile_support(cl, env, BUILD, 'fnv_native_havok_memory', includes, cxx=True,
                             options=(*opts, '/wd4100', '/O2'))
    return {'IO': [io, oei, *files, *compile_zlib(cl, env, sources)], 'HK': [memory],
            'Scene': compile_scene(cl, env)}


def delta(before, after, definitions):
    old, new = set(before['unresolved']), set(after['unresolved'])
    previous, conflicts = set(before['duplicate_definitions']), set(after['duplicate_definitions'])
    supplied = ((old - new) & definitions) - conflicts
    return dict(before=len(old), after=len(new), supplied=sorted(supplied),
                other_removed=sorted(old - new - supplied), added=sorted(new - old),
                duplicates_removed=sorted(previous - conflicts), duplicates_added=sorted(conflicts - previous))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--strict', action='store_true', help='Fail unless the combined image links')
    args = parser.parse_args()
    for folder in ('obj', 'logs'):
        (BUILD / folder).mkdir(parents=True, exist_ok=True)
    hashes = inputs()
    cl, env = find_msvc('x86')
    baseline = probe(cl, env, BUILD, BASE, library_dirs=ROOTS)
    previous = summarize(probe_log(NI_BUILD, BASE).read_text(errors='replace'))
    if any(baseline[k] != previous[k] for k in ('unresolved', 'duplicate_definitions')):
        raise RuntimeError('Baseline differs from the last provider link; rebuild both inputs')

    objects = build_support(cl, env)
    definitions = {name: archive(cl, env, BUILD, name, paths) for name, paths in objects.items()}
    support = tuple(definitions)
    ni = tuple(PROVIDERS)
    groups = dict(gamebryo=ni, io_only=('IO',), hk_only=('HK',), scene_only=('Scene',),
                  support=support, gamebryo_support=ni + support,
                  files=BASE + ('IO',), memory=BASE + ('IO', 'HK'), combined=BASE + support)
    links = {'baseline': baseline}
    for label, group in groups.items():
        links[label] = probe(cl, env, BUILD, group, library_dirs=ROOTS)
    if inputs() != hashes:
        raise RuntimeError('Input libraries changed during the comparison; rerun the probe')

    combined = links['combined']
    changes = delta(baseline, combined, set.union(*definitions.values()))
    report = dict(target='Win32', baseline=BASE, input_sha256=hashes, combined=changes, groups=groups,
                  objects={name: [p.name for p in paths] for name, paths in objects.items()},
                  files=delta(baseline, links['files'], definitions['IO']),
                  memory=delta(links['files'], links['memory'], definitions['HK']),
                  scene=delta(links['memory'], combined, definitions['Scene']), probes=links)
    path = BUILD / 'support-link.json'
    path.write_text(json.dumps(report, indent=2), encoding='utf-8')
    print(f"{len(changes['supplied'])} supplied, {len(changes['added'])} added; "
          f"{changes['before']} -> {changes['after']} missing. Report: {path}")
    # Standalone support archives may require each other, but no cumulative
    # step should add errors and no combination should have conflicting owners.
    for label in ('files', 'memory', 'scene'):
        step = report[label]
        if step['added'] or step['duplicates_added']:
            raise SystemExit(f'{label} introduced new link errors; see {path}')
    if links['gamebryo']['exit_code'] or any(p['duplicate_definitions'] for p in links.values()):
        raise SystemExit(f'Gamebryo base failed or a probe has duplicate symbols; see {path}')
    if args.strict and combined['exit_code']:
        raise SystemExit(1)


if __name__ == '__main__':
    main()
