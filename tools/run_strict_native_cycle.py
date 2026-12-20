#!/usr/bin/env python3
"""Run one guarded, serial x86/x64 strict-link comparison; never commit source."""
import argparse
from contextlib import contextmanager
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

from build_x64 import TARGETS

ROOT = Path(__file__).resolve().parents[1]
ARCHES = ('x86', 'x64')
SETS = ('unresolved', 'duplicate_definitions')


def now():
    return datetime.now(timezone.utc).isoformat()


def load(path):
    return json.loads(path.read_bytes())


def write(path, document):
    # A wake may read a summary while the owning runner is updating it.
    tmp = path.with_name(path.name+'.tmp')
    tmp.write_text(json.dumps(document, indent=2)+'\n', encoding='utf-8')
    os.replace(tmp,path)


@contextmanager
def build_lock(lock, output):
    contents = {'pid': os.getpid(), 'started_utc': now(), 'output': str(output)}
    # Open exclusively: no overlap even when two turns checked availability.
    with lock.open('x',encoding='utf-8') as out:
        json.dump(contents,out)
    try:
        yield
    finally:
        # Never clear a lock that has been replaced with another owner's record.
        if lock.exists() and load(lock) == contents:
            lock.unlink()


def digest(path):
    with path.open('rb') as f:
        return hashlib.file_digest(f,'sha256').hexdigest()


def snapshot(source_dirs):
    result = {}
    for folder in source_dirs:
        for arch in ARCHES:
            entries = [folder/f'objects-{arch}'/'report.json', *(
                folder/f'strict-{arch}'/f for f in
                ('report.json','link.log','link.rsp','startup-frontier.json'))]
            for f in entries:
                result[str(f)] = digest(f)
    return result


def delta(before,after):
    return {
        k: {'removed':sorted(before[k].keys()-after[k].keys()),
            'added':sorted(after[k].keys()-before[k].keys())}
        for k in SETS
    }


def read_strict(path, arch):
    r=load(path)
    if r['target']!=TARGETS[arch] or r['mode']!='strict Windows executable link' or r.get('override_reports')!=[]:
        raise ValueError(f'Not a clean strict {arch} report: {path}')
    return r


def validate_pair(base, candidate, arch, script_exit):
    old_root = base/f'objects-{arch}'
    new_root = candidate/f'objects-{arch}'
    def roster(path):
        b=load(path/'report.json')
        rows=b['results']
        if (b['target']!=TARGETS[arch] or b['syntax_only'] or b['failed'] or
                b['units']!=len(rows) or b['passed']!=len(rows) or
                any(r['error'] or not r['object'] for r in rows) or
                [r['index'] for r in rows]!=list(range(1,len(rows)+1))):
            raise ValueError(f'Incomplete compile roster: {path}')
        return [(r['index'],r['source']) for r in rows]
    if roster(old_root)!=roster(new_root):
        raise ValueError(f'{arch}: compile recipe coverage changed.')
    old=read_strict(base/f'strict-{arch}'/'report.json',arch)
    fresh=candidate/f'strict-{arch}'
    new=read_strict(fresh/'report.json',arch)
    if any(Path(report['build_report']).resolve()!=folder/'report.json'
           for report,folder in ((old,old_root),(new,new_root))):
        raise ValueError(f'{arch}: strict link used a different compile report.')
    for k in ('root','object_count','link_input_object_count','repeated_units_omitted'):
        if old[k]!=new[k]:
            raise ValueError(f'{arch}: strict input coverage changed: {k}')
    if script_exit!=int(bool(new['return_code'])) or bool(new['image'])!=(new['return_code']==0):
        raise ValueError(f'{arch}: compiler-driver exit and linker report disagree.')
    frontier=load(fresh/'startup-frontier.json')
    if frontier['depth']!=6 or frontier['root']!=new['root']:
        raise ValueError(f'{arch}: malformed or incomplete fresh frontier.')
    return old,new


def run(args,path):
    with path.open('w',encoding='utf-8') as out:
        return subprocess.run([sys.executable,'-B','-u',*map(str,args)],cwd=ROOT,
                              stdout=out,stderr=subprocess.STDOUT).returncode


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('baseline',type=Path)
    parser.add_argument('new_output',type=Path)
    parser.add_argument('--protect',type=Path,action='append',default=[])
    parser.add_argument('--expect',type=Path,required=True,
                        help='JSON mapping x86/x64 to reviewed exact unresolved names expected to disappear')
    parser.add_argument('--ffmpeg-root',type=Path,required=True,
                        help='Parent of x86-windows and x64-windows FFmpeg installations')
    parser.add_argument('--jobs',type=int,default=6)
    p=parser.parse_args()
    base,dest,prefix=map(Path.resolve,(p.baseline,p.new_output,p.ffmpeg_root))
    protected=(base,*(f.resolve() for f in p.protect))
    if any(dest.is_relative_to(f) or f.is_relative_to(dest) for f in protected):
        parser.error('New output must be separate from all protected inputs.')
    expected=load(p.expect)
    for a in ARCHES:
        wanted=expected[a]
        if (not isinstance(wanted,list) or not all(isinstance(x,str) and x for x in wanted)
                or len(wanted)!=len(set(wanted))):
            parser.error(f'{a}: expected names must be unique exact strings')
        if not set(wanted)<=read_strict(base/f'strict-{a}'/'report.json',a)['unresolved'].keys():
            parser.error(f'{a}: some expected removal names are absent at baseline.')
    dest.parent.mkdir(parents=True,exist_ok=True)
    lock=ROOT.parent/'.sugarbombs-native-build.lock.json'
    with build_lock(lock,dest):
        dest.mkdir(exist_ok=False)
        pre_hash=snapshot(protected)
        write(dest/'protected-input-sha256.json',pre_hash)
        s={'started_utc':now(),'baseline':str(base),'expected_removals':expected,'runs':{}}
        try:
            for a in ARCHES:
                b=dest/f'objects-{a}'; l=dest/f'strict-{a}'
                d=s['runs'][a]={'started_utc':now()}
                write(dest/'summary.json',s)
                d['compile_exit']=run([ROOT/'tools/build_x64.py','--arch',a,'--out',b,'--jobs',p.jobs],dest/f'{a}-compile.log')
                if d['compile_exit']:
                    continue
                d['strict_script_exit']=run([ROOT/'tools/link_x64.py','--arch',a,'--build',b,'--out',l,
                                              '--ffmpeg',prefix/f'{a}-windows','--frontier-depth','6'],dest/f'{a}-strict.log')
                prior,r=validate_pair(base,dest,a,d['strict_script_exit'])
                x=delta(prior,r)
                write(dest/f'{a}-exact-delta.json',x)
                d.update(link_exit=r['return_code'],image=r['image'],object_count=r['object_count'],
                         input_count=r['link_input_object_count'],unresolved=len(r['unresolved']),
                         duplicates=len(r['duplicate_definitions']),
                         expected_exact_delta=x=={'unresolved':{'removed':sorted(expected[a]),'added':[]},
                                                  'duplicate_definitions':{'removed':[],'added':[]}},finished_utc=now())
                write(dest/'summary.json',s)
        finally:
            s['protected_inputs_unchanged']=snapshot(protected)==pre_hash
            s['finished_utc']=now()
            write(dest/'summary.json',s)
        print(json.dumps(s,indent=2))
        return int(not(s['protected_inputs_unchanged'] and len(s['runs'])==2 and
                       all(d.get('expected_exact_delta') for d in s['runs'].values())))


if __name__=='__main__':
    try:
        raise SystemExit(main())
    except FileExistsError as e:
        print(f'Exclusive lock or output already exists; inspect existing state: {e}',file=sys.stderr)
        raise SystemExit(2)
