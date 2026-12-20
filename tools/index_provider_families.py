#!/usr/bin/env python3
"""Index strict Windows linker diagnostics against the original PC build recipe.

py -3 tools/index_provider_families.py build/units.json BASELINE_DIR NEW_OUTPUT_DIR
BASELINE_DIR holds strict-{x86,x64} and objects-{x86,x64}. Optionally pass a
reviewed-evidence JSON file with --vetted. This never changes link inputs or
chooses aliases. Every address in the resulting graph is an original PC
*recipe* address, never a native x64 VA. See --help for vetted file shape.
"""
import argparse
from collections import Counter, defaultdict
from contextlib import contextmanager
from functools import lru_cache
import gzip
import hashlib
import json
from pathlib import Path, PureWindowsPath
import re

from compare_arch_symbols import SETS, TARGETS, Undecorator, classify, pair_class

LINK_MODE = 'strict Windows executable link'
DIAG = re.compile(r'^(.*?)\s*:\s+error LNK(200[15]|2019):\s+(.*)$')
QUOTED = re.compile(r'^".*"\s+\(([^()\s]+)\)$')
AS_LABEL = re.compile(r'^[^()\s"]+$')
ADDR = re.compile(r'^0x[0-9a-fA-F]{1,8}$')
ACCEPTED_PAIR = {'cpp_spelling_pair', 'c_linkage_only', 'x86_convention_erased_candidate'}


def original_pc_address(value):
    if not isinstance(value, str) or not ADDR.fullmatch(value):
        raise ValueError(f'invalid original PC address: {value!r}')
    return f'0x{int(value,16):08x}'


def quoted_or_raw(value):
    text = value.strip()
    m = QUOTED.fullmatch(text)
    if m:
        return m[1]
    if AS_LABEL.fullmatch(text):
        return text
    return None


def parse_diagnostic(line):
    """Return only exact spelling/object evidence; never pair on a display string."""
    m = DIAG.fullmatch(line.rstrip('\r\n'))
    if not m:
        return None
    obj, code, desc = m.groups()
    obj = obj.strip()
    if not obj:
        return None
    if code == '2005':
        a, sep, b = desc.rpartition(' already defined in ')
        raw = quoted_or_raw(a) if sep and b.strip() else None
        return ('duplicate_definitions', raw, obj, b.strip(), None) if raw else None
    prefix = 'unresolved external symbol '
    if not desc.startswith(prefix):
        return None
    name, sep, caller = desc[len(prefix):].partition(' referenced in function ')
    if (code == '2019') != bool(sep):
        return None
    raw = quoted_or_raw(name)
    return ('unresolved', raw, obj, None, quoted_or_raw(caller) if sep else None) if raw else None


def load_json(path, hashes, key):
    data = path.read_bytes()
    hashes[key] = hashlib.sha256(data).hexdigest()
    return json.loads(data)


def build_object_resolver(build, link, arch, sources):
    if (build.get('target') != TARGETS[arch] or build.get('syntax_only')
            or build.get('failed') != 0 or build.get('passed') != len(sources)
            or len(build['results']) != len(sources)):
        raise ValueError(f'{arch}: build is not the complete native recipe')
    omitted_rows = link['repeated_units_omitted']
    omitted = {r['omitted_index'] for r in omitted_rows}
    if len(omitted)!=len(omitted_rows) or any(
        sources.get(r['omitted_index']) != r['source']
        or sources.get(r['retained_index']) != r['source']
        or r['retained_index'] in omitted for r in omitted_rows
    ):
        raise ValueError(f'{arch}: omitted/retained recipe mismatch')
    entries = defaultdict(list)
    seen = set()
    for row in build['results']:
        i = row['index']
        if i in seen or sources.get(i) != row['source'] or row['error'] or not row['object']:
            raise ValueError(f'{arch}: build/recipe row mismatch at index {i}')
        seen.add(i)
        if i not in omitted:
            p = PureWindowsPath(row['object'])
            entries[p.name.lower()].append((p, i, row['source']))
    if seen != set(sources) or not omitted <= seen:
        raise ValueError(f'{arch}: incomplete object resolver')
    if 'link_input_object_count' in link and sum(map(len,entries.values())) != link['link_input_object_count']:
        raise ValueError(f'{arch}: retained object count mismatch')
    support = {PureWindowsPath(p).name.lower():PureWindowsPath(p) for p in link['native_support']}

    @lru_cache(maxsize=None)
    def resolve(raw):
        result = {'object':raw}
        name = raw.strip('"')
        # Treat .lib(member.obj) as its own spelling rather than guessing on
        # the member basename. Actual recipe object paths must agree if supplied.
        p = PureWindowsPath(name)
        if name.endswith(')') or p.suffix.lower() not in ('.obj','.o'):
            return result
        matches=[(q,i,s) for q,i,s in entries.get(p.name.lower(),[]) if p.name==str(p) or p==q]
        if len(matches)==1:
            _,i,s=matches[0]
            result.update(recipe_index=i,source=s)
        elif p.name.lower() in support and (p.name==str(p) or p==support[p.name.lower()]):
            result['origin']='native_support_object'
        return result
    return resolve, seen-omitted


def index_log(path, report, hashes, hkey):
    # One log row can only assert an exact object/symbol site when its spelling
    # is also an exact report key. The report count and parsed site count stay
    # separate; for LNK2001 the referring function remains unknown.
    found={k:defaultdict(list) for k in SETS}
    misses=Counter()
    samples=[]
    sha=hashlib.sha256()
    with path.open('rb') as f:
        for lineno, b in enumerate(f,1):
            sha.update(b)
            line=b.decode('utf-8',errors='replace')
            if not any(marker in line for marker in ('LNK2001:','LNK2005:','LNK2019:')):
                continue
            d=parse_diagnostic(line)
            if not d or d[1] not in report[d[0]]:
                misses['unparsed' if not d else 'not_exact_report_key']+=1
                if len(samples)<12:
                    samples.append({'line':lineno,'sample':line.rstrip()[:400]})
                continue
            kind,raw,obj,provider,caller=d
            found[kind][raw].append((obj,provider,caller,lineno))
    hashes[hkey]=sha.hexdigest()
    return found, {'unassigned':dict(misses),'unassigned_samples':samples}


def recipe_indexes(recipe, describe):
    addresses=defaultdict(list)
    mappings=defaultdict(list)
    normalized=defaultdict(list)
    literals=defaultdict(list)
    sources={}
    for index, unit in enumerate(recipe['units'],1):
        source=unit['source']
        sources[index]=source
        for f in unit['functions']:
            address=original_pc_address(f['address'])
            symbol=f['symbol']
            addresses[address].append({'recipe_index':index,'source':source,'symbol':symbol,
                                       'size':f['size'],'fold_aliases':list(f.get('fold_aliases',[]))})
            mappings[symbol].append((index,address,'recipe_function'))
            for alias in f.get('fold_aliases',[]):
                mappings[alias].append((index,address,'recipe_fold_alias'))
        for symbol,address in unit.get('symbols',{}).items():
            mappings[symbol].append((index,original_pc_address(address),'recipe_reference_binding'))
        for symbol in unit.get('literal_symbols',[]):
            literals[symbol].append(index)
    for symbol in mappings:
        key,row=describe(symbol,'x86')
        normalized[key].append(row)
    return sources,addresses,mappings,normalized,literals


def manifest_candidates(raw, arch, describe, mappings, normalized, source, ref_indices, live_key_count):
    key, native=describe(raw,arch)
    peers=normalized.get(key,[]) if arch=='x64' else []
    address_groups=defaultdict(list)
    by_symbol={raw:'exact_raw'} if raw in mappings else {}
    for pc in peers:
        if pc['raw']==raw:
            continue
        tier=pair_class(key,[pc],[native])
        if tier in ACCEPTED_PAIR:
            by_symbol[pc['raw']]=tier
    for original,kind in sorted(by_symbol.items()):
        for i,address,binding in mappings[original]:
            address_groups[address].append({'recipe_index':i,'source':source[i],'mapping_kind':binding,
                                            'pc_symbol':original,'match_tier':kind,
                                            'same_referring_recipe_index':i in ref_indices,
                                            'normalized_bucket_ambiguous':kind!='exact_raw' and
                                                (len(peers)>1 or live_key_count>1)})
    return address_groups


def vetted_records(document):
    """Validate shape only; trust remains expressly supplied-by-caller."""
    if document.get('schema')!=1 or not isinstance(document.get('records'),list):
        raise ValueError('expected vetted schema 1 document with records list')
    out=defaultdict(list)
    seen=set()
    for row in document['records']:
        i=row['provider_recipe_index']
        if (row['arch'] not in TARGETS or type(i) is not int or i<=0
                or not all(isinstance(row.get(k),str) and row[k].strip()
                           for k in ('raw_symbol','provider_symbol','evidence_reference','reviewer'))):
            raise ValueError(f'invalid vetted record: {row!r}')
        address=original_pc_address(row['original_pc_address'])
        key=(row['arch'],row['raw_symbol'])
        unique=(*key,address,i,row['provider_symbol'])
        if unique in seen:
            raise ValueError(f'duplicate vetted record {unique!r}')
        seen.add(unique)
        out[key].append({**row,'original_pc_address':address,'evidence_status':'externally_supplied_vetted'})
    return out


@contextmanager
def output_lines(path):
    with path.open('xb') as binary:
        with gzip.GzipFile(fileobj=binary,mode='wb',mtime=0,compresslevel=4) as compressed:
            def emit(row):
                compressed.write((json.dumps(row,sort_keys=True,separators=(',',':'))+'\n').encode('ascii'))
            yield emit


def candidate_risk(candidate, providers, competing, symbol):
    if candidate['supplied_vetted_evidence']:
        return 'review_supplied_evidence'
    if (competing or len(providers)!=1 or any(p['fold_aliases'] for p in providers)
            or any(p['normalized_bucket_ambiguous'] for p in candidate['mapping_evidence'])):
        return 'ambiguous_owner_or_signature'
    if symbol.startswith('__imp_'):
        return 'weak_spelling_or_import'
    p=providers[0]
    if not any(m['pc_symbol']==p['symbol'] for m in candidate['mapping_evidence']):
        return 'shared_pc_address_only'
    strong=[m for m in candidate['mapping_evidence'] if m['pc_symbol']==p['symbol']
            and m['match_tier'] in ('exact_raw','cpp_spelling_pair')]
    if not strong:
        return 'weak_spelling_or_import'
    if any(m['same_referring_recipe_index'] for m in strong):
        return 'corroborated_recipe_lead'
    return 'unlocalized_recipe_lead'


def add_family(families, row, candidate, provider):
    # Addresses alone are not identities. Each original recipe row and symbol
    # is a different review packet even if the PC address was folded/reused.
    key=(candidate['original_pc_address'],provider['recipe_index'],provider['symbol'])
    data=families.setdefault(key,{'provider':{k:v for k,v in provider.items() if k!='retained_on_target'},
                                  'edges':[],'sources':set(),'strong_sources':set()})
    refs={s['source'] for s in row['referring_objects'] if 'source' in s}
    exact_vetted=any(v['provider_recipe_index']==provider['recipe_index'] and
                     v['provider_symbol']==provider['symbol'] for v in candidate['supplied_vetted_evidence'])
    confidence=candidate['confidence_risk']
    if confidence=='review_supplied_evidence' and not exact_vetted:
        # A vetted owner doesn't transfer status to other providers at its address.
        confidence='ambiguous_owner_or_signature'
    data['sources'].update(refs)
    if provider['retained_on_target'] and confidence in (
        'review_supplied_evidence','corroborated_recipe_lead','unlocalized_recipe_lead'
    ):
        data['strong_sources'].update(refs)
    data['edges'].append({'arch':row['arch'],'raw_symbol':row['raw_symbol'],'referring_tu_count':len(refs),
                          'confidence_risk':confidence,'vetted_for_this_provider':exact_vetted,
                          'provider_recipe_row_retained_on_target':provider['retained_on_target'],
                          'frontier_depth':min((f['depth'] for f in row['frontier_stops']),default=None)})


def emit_families(path, families):
    def priority(key):
        d=families[key]
        c=Counter(e['confidence_risk'] for e in d['edges'])
        high=[e for e in d['edges'] if e['provider_recipe_row_retained_on_target']
              and e['confidence_risk'] in ('review_supplied_evidence','corroborated_recipe_lead','unlocalized_recipe_lead')]
        arches={e['arch'] for e in high}
        strong=Counter(e['confidence_risk'] for e in high)
        frontier=sum(e['frontier_depth'] is not None for e in high)
        # Large address-only or folded fan-out cannot raise packet rank.
        return (-strong['review_supplied_evidence'],-len(arches),-strong['corroborated_recipe_lead'],
                -len(high),-frontier,-len(d['strong_sources']),sum(c[t] for t in ('ambiguous_owner_or_signature','shared_pc_address_only','weak_spelling_or_import')),key)
    with output_lines(path) as emit:
        for rank,key in enumerate(sorted(families,key=priority),1):
            d=families[key]
            emit({'rank':rank,'original_pc_address':key[0],'recipe_provider':d['provider'],
                  'target_spread':sorted({e['arch'] for e in d['edges']}),
                  'referring_tu_span':len(d['sources']),'strong_lead_tu_span':len(d['strong_sources']),
                  'affected_per_arch_names':len(d['edges']),
                  'confidence_counts':dict(Counter(e['confidence_risk'] for e in d['edges'])),
                  'edges':d['edges']})


def index_target(arch, base, out, hashes, indexes, describe, vetted, seen_vetted, families):
    strict=base/f'strict-{arch}'
    report=load_json(strict/'report.json',hashes,f'{arch}/strict_report')
    build_path=base/f'objects-{arch}'/'report.json'
    build=load_json(build_path,hashes,f'{arch}/build_report')
    frontier=load_json(strict/'startup-frontier.json',hashes,f'{arch}/frontier')
    if report['target']!=TARGETS[arch] or report['mode']!=LINK_MODE or report.get('override_reports'):
        raise ValueError(f'{arch}: expected strict no-override native report')
    if Path(report['build_report']).resolve()!=build_path.resolve():
        raise ValueError(f'{arch}: strict LINK report references a different build report')
    if frontier['depth']!=6 or frontier['root']!=report['root']:
        raise ValueError(f'{arch}: unexpected frontier depth/root')
    for k in SETS:
        if not isinstance(report.get(k),dict) or not all(type(i) is int and i>0 for i in report[k].values()):
            raise ValueError(f'{arch}: bad report dictionary {k}')
    source, providers, mappings, keys, literals=indexes
    resolve,retained=build_object_resolver(build,report,arch,source)
    logs,diag=index_log(strict/'link.log',report,hashes,f'{arch}/link_log')
    if diag['unassigned'] or any(
        len(logs[k].get(raw,()))!=count for k in SETS for raw,count in report[k].items()
    ):
        raise ValueError(f'{arch}: exact LINK diagnostics do not reconstruct strict report: {diag!r}')
    f_by=defaultdict(list)
    for f in frontier['stops']:
        f_by[f['symbol']].append(f)
    stats={'link_parsing':diag}
    for set_name in SETS:
        keys_live=Counter(describe(raw,arch)[0] for raw in report[set_name])
        counts=Counter()
        with output_lines(out/f'{arch}-{set_name}.jsonl.gz') as emit:
            for raw,count in sorted(report[set_name].items()):
                key,spelling=describe(raw,arch)
                sites=[]
                unique_objects={}
                for obj,other,caller,line in logs[set_name].get(raw,[]):
                    site={'line':line}
                    if other is not None:
                        site.update(definition=resolve(obj),already_defined_in=resolve(other))
                    else:
                        site.update(referring=resolve(obj),referring_function_raw=caller)
                        unique_objects[obj]=resolve(obj)
                    sites.append(site)
                ref_indices={o['recipe_index'] for o in unique_objects.values() if 'recipe_index' in o}
                row={'arch':arch,'raw_symbol':raw,'symbol_kind':key[1],'scope':key[0],
                     'comparison_key':key[2],
                     'display_signature':spelling.get('display') or
                         (describe_full(raw,describe) if key[1]=='opaque' else None),
                     'linker_count':count,'diagnostic_sites':sites,'referring_objects':list(unique_objects.values()),
                     'frontier_stops':f_by.get(raw,[]),
                     'literal_recipe_mentions':[{'recipe_index':i,'source':source[i]} for i in literals.get(raw,[])]}
                if key[1]=='c-linkage':
                    row['c_linkage_evidence']={k:spelling[k] for k in ('convention','stack_suffix')}
                a=manifest_candidates(raw,arch,describe,mappings,keys,source,ref_indices,keys_live[key])
                v=vetted.get((arch,raw),[]) if set_name=='unresolved' else []
                if v:
                    seen_vetted.add((arch,raw))
                v_by=defaultdict(list)
                for claim in v:
                    va=claim['original_pc_address']
                    if not any(p['recipe_index']==claim['provider_recipe_index'] and p['symbol']==claim['provider_symbol']
                               for p in providers.get(va,[])):
                        raise ValueError(f'vetted record does not name an exact recipe provider: {claim!r}')
                    v_by[va].append(claim)
                    a.setdefault(va,[])
                row['original_pc_address_candidates']=[]
                for addr,match in sorted(a.items()):
                    pool=[{**p,'retained_on_target':p['recipe_index'] in retained} for p in providers.get(addr,[])]
                    candidate={'original_pc_address':addr,'mapping_evidence':match,
                               'recipe_declared_providers':pool,'supplied_vetted_evidence':v_by.get(addr,[])}
                    candidate['confidence_risk']=candidate_risk(candidate,pool,len(a)>1,raw)
                    row['original_pc_address_candidates'].append(candidate)
                    if set_name=='unresolved':
                        for p in pool:
                            add_family(families,row,candidate,p)
                emit(row)
                counts['raw_names']+=1
                counts['report_diagnostic_count_sum']+=count
                counts['exact_log_site_count']+=len(sites)
                counts['with_exact_log_site']+=bool(sites)
                counts['report_count_mismatch_names']+=len(sites)!=count
                counts['with_original_pc_candidate']+=bool(a)
                counts['with_recipe_declared_provider']+=any(providers.get(x) for x in a)
                counts['with_multiple_original_addresses']+=len(a)>1
                counts['with_frontier_stop']+=bool(row['frontier_stops'])
        stats[set_name]=dict(counts)
    return stats


def describe_full(raw, describe):
    # Some symbols are intentionally opaque for comparison but still have a
    # display string. Record that text without using it to group endpoints.
    bare=raw[6:] if raw.startswith('__imp_') else raw
    return describe.full(bare) if bare.startswith('?') else None


def run(manifest, base, out, vetted_file=None):
    hashes={}
    recipe=load_json(manifest,hashes,'manifest')
    und=Undecorator()
    full=lru_cache(maxsize=80000)(und)
    @lru_cache(maxsize=100000)
    def describe(raw,arch):
        return classify(raw,arch,full)
    describe.full=full
    indexes=recipe_indexes(recipe,describe)
    vetted=vetted_records(load_json(vetted_file,hashes,'vetted')) if vetted_file else {}
    seen=set()
    families={}
    out.mkdir(parents=True,exist_ok=False)
    stats={a:index_target(a,base,out,hashes,indexes,describe,vetted,seen,families) for a in TARGETS}
    if seen!=set(vetted):
        raise ValueError('vetted records not seen in matching unresolved inventory: '+repr(sorted(set(vetted)-seen)))
    emit_families(out/'provider_review_queue.jsonl.gz',families)
    summary={'format':1,'input_sha256':hashes,'targets':stats,
             'provider_review_packets':len(families),'supplied_vetted_records':sum(map(len,vetted.values())),
             'limitations':['Dependencies, addresses, and recipe provider rows are not merged or aliased.',
                            'Recipe presence is not native COFF definition/proven ownership or runtime validation.',
                            'Original PC recipe addresses are never native x64 addresses.',
                            'Exact diagnostics can lack a referrer function, library source, or parseable symbols.',
                            'Rank is a review queue, not predicted or additive resolutions.',
                            'Caller bindings at the same address as a differently named body are address-only leads.',
                            'Vetted evidence, when used, is attributed to the supplied reviewer/reference but not independently authenticated.']}
    (out/'summary.json').write_text(json.dumps(summary,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    return summary


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__,epilog='Vetted JSON: {"schema":1,"records":[{"arch":"x64","raw_symbol":"...","original_pc_address":"0x...","provider_recipe_index":1,"provider_symbol":"...","evidence_reference":"...","reviewer":"..."}]}')
    p.add_argument('manifest',type=Path)
    p.add_argument('baseline',type=Path)
    p.add_argument('new_output',type=Path)
    p.add_argument('--vetted',type=Path)
    a=p.parse_args()
    print(json.dumps(run(a.manifest,a.baseline,a.new_output,a.vetted),indent=2,sort_keys=True))
