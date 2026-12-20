"""Rank code and linker work without modifying the build. Addresses are leads, never fixes."""
from bisect import bisect_right
from collections import Counter, defaultdict
from pathlib import Path
import re

from reports import ROOT, MODULES, read
from x64_frontier import Object, I386
from link_x64 import DIAGNOSTIC, UNRESOLVED, MULTIPLE_DEFINITION, symbol_token

SOURCE = {
    'Readability': (r'\b(?:reinterpret_cast|const_cast)\s*<', 'Explicit reinterpret / const casts'),
    'Types': (r'\b(?:unk|pad|filler|unknown)_?(?:0x)?[0-9a-fA-F]+\b', 'Unknown / padding identifiers'),
    'Placement': (r'//\s*@fnv\s+0x[0-9a-fA-F]+', 'Staging / unmapped function markers'),
    'Naming': (r'\b(?:FUN|DAT|Unk)_[0-9a-fA-F]+\b', 'Placeholder identifiers'),
}
FUN = re.compile(r'FUN_[0-9a-fA-F]{8}')
DAT = re.compile(r'(?:DAT|g)_[0-9a-fA-F]{8}')
DATA_START = 0xfdf000


def module(path):
    parts = path.split('/')
    if parts[0] == 'include':
        return 'Headers'
    if len(parts) < 2:
        return 'Support'
    if parts[1] == 'gamebryo2.2' and len(parts) > 4:
        return 'Gamebryo / ' + parts[3]
    return next((m for m in MODULES if m.lower() == parts[1]), parts[1])


patterns = [re.compile(expr) for expr,_ in SOURCE.values()]


def supported(path):
    return Path(path).suffix.lower() in ('.h','.cpp','.hpp','.inl','.c','.cc','.cxx')


def metrics(path, counts):
    result = list(counts)
    if not path.startswith(('src/staging/', 'src/unmapped/')):
        result[2] = 0
    return result


def source_metrics(files, cache):
    result = {}
    for path in files:
        p = ROOT/path
        if not p.is_file() or not supported(path):
            continue
        stamp = [p.stat().st_mtime_ns, p.stat().st_size]
        if cache.get(path, [None])[0] != stamp:
            data = p.read_bytes().decode('latin1')
            counts = [len(pattern.findall(data)) for pattern in patterns]
            counts = metrics(path,counts)
            cache[path] = [stamp, counts]
        result[path] = cache[path][1]
    return result


def index(units):
    functions = defaultdict(set)
    symbols = defaultdict(set)
    locations = defaultdict(set)
    ends = defaultdict(int)
    for u in units:
        for f in u['functions']:
            a = int(f['address'],16)
            functions[a].add(f['symbol'])
            ends[a] = max(ends[a],a+f['size'])
        for name, address in u.get('symbols',{}).items():
            a = int(address,16)
            symbols[name].add(a)
            locations[a].add(name)
    return functions, symbols, locations, sorted(ends), ends

def classification(name, idx):
    functions, symbols, _, starts, ends = idx
    addresses = symbols.get(name, ())
    if len(addresses) != 1:
        return 'Ambiguous' if addresses else 'Unmapped', None, set()
    a, = addresses
    if a >= DATA_START:
        return ('Data placeholder' if DAT.search(name) else 'Named data'), a, set()
    others = functions.get(a,set()) - {name}
    if others:
        if FUN.search(name) and any(not FUN.search(x) for x in others):
            return 'Call placeholder', a, others
        return 'Same start', a, others
    i = bisect_right(starts,a)-1
    if i >= 0 and a < ends[starts[i]]:
        return 'Inside function', a, set()
    return 'No mapped body', a, set()


def diagnostic_sources(folder, units):
    """An object is a diagnostic participant, not a measure of runtime calls."""
    by_name = defaultdict(set)
    with (folder/'link.log').open(errors='replace') as stream:
        for line in stream:
            d = DIAGNOSTIC.search(line)
            if not d:
                continue
            match = UNRESOLVED.search(d[2]) or MULTIPLE_DEFINITION.search(d[2])
            if match:
                names = [line[:d.start()].split(' : ')[0]]
                if match.re == MULTIPLE_DEFINITION:
                    names.append(match[2].strip())
                for obj in names:
                    i = re.match(r'(\d+)-',Path(obj).name)
                    if i and 0 < int(i[1]) <= len(units):
                        by_name[symbol_token(match[1])].add(units[int(i[1])-1]['source'])
    return by_name

def providers(folder, report, needed, cache):
    """Scan the actual strict response list, including the support objects."""
    paths = [Path(s.strip('"')) for s in (folder/'link.rsp').read_text(encoding='utf-8-sig').splitlines()
             if s.rstrip('"').lower().endswith('.obj')]
    if len(paths) != report['link_input_object_count'] + len(report['native_support']):
        raise ValueError('Response-file object coverage changed')
    hits = defaultdict(list)
    stamps = [[str(p),p.stat().st_size,p.stat().st_mtime_ns] for p in paths]
    if cache.get('files') == stamps and cache.get('needed') == sorted(needed):
        return cache['hits']
    for p in paths:
        if not p.resolve().is_relative_to((ROOT/'out').resolve()):
            raise ValueError('COFF scan limited to local out/ inputs')
        obj = Object(p)
        if obj.machine != I386:
            raise ValueError('Mixed architectures')
        for sym in obj.symbols:
            if sym and sym.storage == 2 and sym.section > 0 and sym.name in needed:
                hits[sym.name].append(p.name)
    cache.update(files=stamps, needed=sorted(needed), hits=dict(hits))
    return hits


def alternatives(name, kind, addr, others, idx):
    """Keep all address ambiguity visible; data additionally needs matching type decoration."""
    if addr is None:
        return []
    _, symbols, locations, _, _ = idx
    if kind in ('Named data', 'Data placeholder'):
        if '@@3' not in name:
            return []
        suffix = name.rsplit('@@3',1)[1]
        others = {s for s in locations[addr] if s != name and '@@3' in s
                  and s.rsplit('@@3',1)[1] == suffix}
    return sorted(other for other in others if other not in symbols or symbols[other] == {addr})

def work(folder, report, sets, units, cache, scan=True):
    idx = index(units)
    kinds, proposals = {}, {}
    for name in sorted(sets['missing'] | sets['duplicates']):
        kind, a, others = classification(name,idx)
        kinds[name] = (kind,a)
        if name in sets['missing']:
            candidates = alternatives(name,kind,a,others,idx)
            if candidates:
                proposals[name] = candidates
    wanted = {x for group in proposals.values() for x in group} - sets['missing'] - sets['duplicates']
    evidence = providers(folder, report, wanted, cache) if scan else {}
    sources = diagnostic_sources(folder, units)
    raw = []
    for name,(kind,a) in kinds.items():
        alts = proposals.get(name,[])
        compiled = [s for s in alts if evidence.get(s)]
        unique = len(compiled)==1 and len(evidence[compiled[0]])==1
        raw.append(dict(name=name, kind=kind, address=f'0x{a:08x}' if a is not None else '',
                        startup=name in sets['startup'], duplicate=name in sets['duplicates'],
                        hits=report['unresolved'].get(name,report['duplicate_definitions'].get(name,0)),
                        files=sorted(sources[name]), unique=unique,
                        candidates=[(s, evidence.get(s,[])) for s in (compiled or alts)[:8]],
                        total=len(alts)))
    raw.sort(key=lambda r:(not r['unique'],not r['startup'],not r['duplicate'],-r['hits'],r['name']))
    return raw
