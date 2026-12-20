"""Read-only evidence for the Win32 board. No build or game is started here."""
from collections import Counter
from datetime import datetime, timezone
from itertools import combinations
from pathlib import Path
import json
import re
import subprocess
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from build_native_modules import MODULES, probe_log
from build_niobject import PROVIDERS, SCENE_CONSUMERS
from link_x64 import summarize

TARGET = 'i686-pc-windows-msvc'
BASE = dict(missing=126179, duplicates=617, startup=1494, modular=8057)
ROW = re.compile(r'^\| (int(\d+)[a-z]*)/strict-x86[^|]*\|\s*([\d,]+)\s*\|\s*([\d,]+)\s*\|\s*([\d,]+)\s*\|', re.M)
STATS = ('missing', 'duplicates', 'startup')


def read(path):
    return json.loads(path.read_bytes())


def git(*args):
    return subprocess.check_output(['git', '--no-optional-locks', *args], cwd=ROOT,
                                   encoding='utf-8', errors='replace').strip()


def now():
    return datetime.now(timezone.utc).isoformat(timespec='seconds')


def rows(text):
    return [dict(key=key, label='E'+num, **dict(zip(STATS, [int(v.replace(',', '')) for v in totals])))
            for key, num, *totals in ROW.findall(text)]


def strict(folder):
    report = read(folder/'report.json')
    if (report['target'] != TARGET or report['mode'] != 'strict Windows executable link'
            or report.get('port_stubs') or report['root'] != '_WinMain@16'
            or report['return_code'] not in (0, 1120, 1169)
            or bool(report['image']) != (report['return_code'] == 0)):
        raise ValueError('Not a completed strict Win32 link: ' + folder.name)
    result = dict(missing=set(report['unresolved']), duplicates=set(report['duplicate_definitions']))
    if bool(report['return_code']) != bool(result['missing'] or result['duplicates']):
        raise ValueError('Strict result contradicts diagnostic counts')
    trace = read(folder/'startup-frontier.json')
    if trace['depth'] != 6 or trace['root'] != report['root']:
        raise ValueError('Expected depth-six WinMain trace')
    result['startup'] = {s['symbol'] for s in trace['stops'] if s['kind'] == 'unresolved by LINK'}
    if not result['startup'] <= result['missing']:
        raise ValueError('Startup trace and linker report disagree')
    return report, result


def delta(before, after):
    return {key: dict(added=sorted(after[key] - before[key]), removed=sorted(before[key] - after[key]))
            for key in STATS}


def coverage(r):
    return (r['object_count'], r['link_input_object_count'], r['repeated_units_omitted'])


def history(records, out, cache):
    """Only use the accepted folder for each checkpoint, never the newest retry."""
    previous = prev_key = None
    for row in records:
        folder = out/row['key']/'strict-x86'
        files = [folder/n for n in ('report.json', 'startup-frontier.json')]
        if not all(f.is_file() for f in files):
            previous = prev_key = None
            continue
        stamp = [v for f in files for v in (f.stat().st_size, f.stat().st_mtime_ns)]
        key = row['key']
        token = [stamp, prev_key, [row[k] for k in STATS]]
        item = cache.get(key, {})
        if item.get('token') != token or row is records[-1]:
            report, names = strict(folder)
            if any(len(names[k]) != row[k] for k in STATS):
                raise ValueError(f'{key}: accepted counts differ from saved output')
            item = {'token':token, 'objects':report['object_count'], 'inputs':report['link_input_object_count'],
                    'exit':report['return_code'], 'overlays':len(report['override_reports'])}
            if previous:
                old, before = strict(previous)
                if coverage(old) == coverage(report):
                    item['delta'] = delta(before, names)
                else:
                    item['coverageChange'] = True
            cache[key] = item
        row.update({k:v for k,v in item.items() if k != 'token'})
        previous, prev_key = folder, [key, stamp]
    return records


def commits(records):
    data = git('log', '--first-parent', '--format=%H%x09%cI%x09%an%x09%s', '-n', '1000')
    tagged, recent = {}, []
    for line in data.splitlines():
        sha, date, author, title = line.split('\t', 3)
        tag = re.search(r' \((E\d+)\)$', title)
        # The integrated int280 link is NOT the earlier recovery commit.
        label = tag[1] if tag else ('E280' if sha.startswith('c2d66bc2') else None)
        c = dict(sha=sha, date=date, author=author, title=title[:tag.start()] if tag else title)
        if label and label not in tagged:
            tagged[label] = c
        if len(recent) < 120:
            recent.append(dict(c, label=label))
    for row in records:
        row.update(tagged.get(row['label'], {}))
    return recent


def probe(result):
    return dict(missing=len(result['unresolved']), duplicates=len(result['duplicate_definitions']))


def matrix(folder):
    data = read(folder/'module-link.json')
    results = data['probes']
    expected = {'+'.join(g) for n in range(1, len(MODULES)+1) for g in combinations(MODULES,n)}
    if data['target'] != TARGET or set(results) != expected or any(
            v['exit_code'] not in (0,1120,1169) or bool(v['exit_code']) != bool(
                v['unresolved'] or v['duplicate_definitions']) for v in results.values()):
        raise ValueError('Incomplete Bethesda matrix')
    build = read(folder/'report.json')
    if build['target'] != TARGET or build['failed'] or build['syntax_only']:
        raise ValueError('Incomplete Win32 module build')
    counts = Counter(r['source'].split('/')[1] for r in build['results'] if not r['error'])
    return dict(source=folder.name, combinations=len(results),
                conflicts=sum(bool(p['duplicate_definitions']) for p in results.values()),
                total=probe(results['+'.join(MODULES)]),
                modules=[dict(name=m, units=counts[m.lower()], **probe(results[m]),
                              supplied={e['consumer']:len(e['supplied']) for e in data['dependencies']
                                        if e['provider']==m and e['supplied']}) for m in MODULES])


def modular(folder):
    """Saved integration probes or the normal build_native_support outputs."""
    counts = {}
    if (folder/'modreprobe').is_dir():
        ni = tuple(PROVIDERS)
        for stage, group in [('base', ni), ('bethesda', MODULES+ni),
                             ('combined', MODULES+ni+('IO','HK','Scene'))]:
            p = probe_log(folder/'modreprobe', group)
            log = p.read_text(errors='replace')
            data = summarize(log)
            if log and not re.search(r'fatal error LNK(?:1120|1169):[^\n]*\s*\Z',log):
                raise ValueError('Incomplete or unrecognized probe: '+p.name)
            if not p.stat().st_size and stage != 'base':
                raise ValueError('No evidence of a completed probe: '+p.name)
            counts[stage] = probe(data)
        # A zero-byte log is not by itself proof of LINK success.
        counts['confirmed'] = False
    else:
        ni = read(folder/'niobject-x86'/(list(PROVIDERS)[-1].lower()+'-link.json'))
        sup = read(folder/'support-x86'/'support-link.json')
        if sup['target'] != 'Win32' or sup['baseline'] != list(MODULES)+list(PROVIDERS):
            raise ValueError('Mismatched support report')
        for stage, key in [('base','gamebryo'),('bethesda','combined')]:
            counts[stage] = dict(missing=ni[key]['after'], duplicates=len(ni[key]['duplicates_after']))
        counts['confirmed'] = bool(ni['gamebryo']['linked'])
        counts['combined'] = probe(sup['probes']['combined'])
    def listing(d):
        return [dict(name=k, files=v if isinstance(v,list) else [v]) for k,v in d.items()]
    return dict(source=folder.name, providers=listing(PROVIDERS), scene=listing(SCENE_CONSUMERS), **counts)

def local_reports(out, cache, manifest):
    text = (ROOT/'WIN32_LINK_PROGRESS.md').read_text(encoding='utf-8')
    ledger = rows(text)
    if any(int(a['label'][1:])>=int(b['label'][1:]) for a,b in zip(ledger,ledger[1:])):
        raise ValueError('Accepted checkpoint IDs must increase')
    if not ledger:
        raise ValueError('No accepted strict report in WIN32_LINK_PROGRESS.md')
    records = history(ledger, out, cache.setdefault('history',{}))
    latest = records[-1]
    folder = out/latest['key']/'strict-x86'
    report, sets = strict(folder)
    if report['object_count'] != len(manifest['units']):
        raise ValueError('Manifest does not match strict object roster')
    return records, folder, report, sets
