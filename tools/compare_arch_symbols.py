#!/usr/bin/env python3
"""Compare strict MSVC linker reports as dependency *spellings*, not source/ABI equality.

Usage: py -3 tools/compare_arch_symbols.py x86/report.json x64/report.json NEW_OUTPUT_DIR
Requires Windows DbgHelp; preserves every raw name, count and full displayed signature.
Produces summary.json and a deterministic compressed JSON-Lines inventory for each set.
No baselines are written; output directory must not exist.
"""
import argparse
from collections import Counter, defaultdict
import ctypes
from functools import lru_cache
import gzip
import hashlib
import json
from pathlib import Path
import re

SETS = ('unresolved', 'duplicate_definitions')
TARGETS = {'x86': 'i686-pc-windows-msvc', 'x64': 'x86_64-pc-windows-msvc'}
ID = r'[A-Za-z_$][A-Za-z0-9_$]*'
NONDEFAULT = re.compile(r'__(?:stdcall|fastcall|vectorcall|clrcall|thiscall|cdecl)\b')
MEMBER = re.compile(r"^(?:private|protected|public): (?!static\b)([^()]*?)(?<!\w)__thiscall (?=[^()]*::)")
EXPLICIT_OR_SPECIAL = re.compile(r'\?A0x|\?\d+\?\?|__ptr(?:32|64)@')

class Undecorator:
    """UNDNAME_COMPLETE, one calling thread; no name-only or suppression flags."""
    def __init__(self):
        dll = ctypes.WinDLL('dbghelp.dll', winmode=0x800)  # LOAD_LIBRARY_SEARCH_SYSTEM32
        self.fn = dll.UnDecorateSymbolName
        self.fn.argtypes = [ctypes.c_char_p, ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32]
        self.fn.restype = ctypes.c_uint32
        self.buf = ctypes.create_string_buffer(65536)

    def __call__(self, symbol):
        try:
            n = self.fn(symbol.encode('ascii'), self.buf, len(self.buf), 0)
            if not n or n >= len(self.buf)-1:
                return None
            t = self.buf.value.decode('ascii')
            return t if t and t != symbol else None
        except UnicodeError:
            return None

def c_spelling(raw, arch):
    if arch == 'x86':
        for pattern, conv in ((r'_('+ID+r')@(\d+)', 'stdcall'),
                              (r'@('+ID+r')@(\d+)', 'fastcall'),
                              (r'('+ID+r')@@(\d+)', 'vectorcall'),
                              (r'_('+ID+r')', 'leading underscore; C code or data')):
            m = re.fullmatch(pattern, raw)
            if m:
                return m[1], conv, m[2] if len(m.groups()) > 1 else None
    else:
        m = re.fullmatch(r'('+ID+r')@@(\d+)',raw)
        if m:
            return m[1], 'vectorcall', m[2]
        if re.fullmatch(ID, raw):
            return raw, 'undecorated; C code or data', None
    return None

def outer_cc(raw, display):
    """Recognize just the outer convention; never canonicalize a nested callback."""
    m=MEMBER.match(display)
    if m and not NONDEFAULT.search(m[1]):
        return m.end()-len('__thiscall '), '__thiscall', 'E'
    m=re.search(r'(?<!\w)__(stdcall|fastcall) (?=[^ (])',display)
    if m and '(' not in display[:m.start()] and not NONDEFAULT.search(display[:m.start()]):
        code={'stdcall':'G','fastcall':'I'}[m[1]]
        if re.search(r'@(?:Y|[CKS]|[A-X][ABCD])'+code,raw):
            return m.start(),m[0].rstrip(),code
    return None

def classify(symbol, arch, und):
    imported = symbol.startswith('__imp_')
    raw = symbol[6:] if imported else symbol
    scope = 'import' if imported else 'direct'
    if raw.startswith('?'):
        display = und(raw)
        if (display and not raw.startswith('??_C@') and not EXPLICIT_OR_SPECIAL.search(raw)
                and not any(x in display for x in ('anonymous namespace', 'string literal', 'anonymous union'))):
            norm = display
            if arch == 'x64':
                norm = re.sub(r' __ptr64\b', '', norm)
            if arch == 'x86':
                cc=outer_cc(raw,norm)
                if cc:
                    at,token,_=cc
                    norm=norm[:at]+'__cdecl'+norm[at+len(token):]
            return (scope, 'cpp', norm.strip()), {'raw':symbol,'display':display}
    else:
        c = c_spelling(raw, arch)
        if c:
            return (scope, 'c-linkage', c[0]), {'raw': symbol,'convention':c[1],'stack_suffix':c[2]}
    return (scope, 'opaque', raw), {'raw':symbol}

def admissible_raw_edits(a, b, member):
    """Conservative second gate after full DbgHelp key equality. Only add x64 E markers
    or project the one proven outer calling-convention token to A. Never delete a type token
    or change its signedness, indirection, tag, name, or template integer argument.
    Validation is not a C++ type prover (C linkage, data arrays, folds, custom ABI).
    """
    @lru_cache(None)
    def check(i,j,changed):
        # Fast-forward mandatory equal, non-E runs. Ambiguous E is handled below.
        while i<len(a) and j<len(b) and a[i]==b[j] and a[i]!='E':
            i+=1
            j+=1
        if j==len(b):
            return i==len(a) and changed==bool(member)
        if len(b)-j < len(a)-i:
            return False
        if i<len(a) and a[i]==b[j] and check(i+1,j+1,changed):
            return True
        if b[j]=='E' and len(b)-j>len(a)-i and check(i,j+1,changed):
            return True
        return (member and not changed and 1<=i<len(a) and a[i]==member and b[j]=='A'
                and ((i>=2 and a[i-2] in 'ABCDEFGHIJKLMNOPQRSTUVWX' and a[i-1] in 'ABCD')
                     or (i>=2 and a[i-2]=='@' and a[i-1] in 'YCKS'))
                and check(i+1,j+1,True))
    try:
        return check(0,0,False)
    except RecursionError:
        return False

def pair_class(key, l, r):
    if not l or not r:
        return 'x86_only_spelling' if l else 'x64_only_spelling'
    if len(l)!=1 or len(r)!=1:
        return 'ambiguous'
    a,b=l[0],r[0]
    if a['raw']==b['raw']:
        return 'raw_identical'
    if key[1]=='c-linkage':
        # Win64 normally forgets the prototype/Win32 stack decoration. If both
        # spellings retain vectorcall or a suffix, keep incompatible ones apart.
        if b['convention']=='vectorcall' and (a['convention']!='vectorcall' or a['stack_suffix']!=b['stack_suffix']):
            return 'unverified_pair'
        if a['convention']=='vectorcall' and b['convention']!='vectorcall':
            return 'unverified_pair'
        return 'c_linkage_only'
    if key[1]=='cpp':
        cc=outer_cc(a['raw'],a['display'])
        code=cc[2] if cc else None
        if admissible_raw_edits(a['raw'],b['raw'],code):
            return 'x86_convention_erased_candidate' if code in ('G','I') else 'cpp_spelling_pair'
    return 'unverified_pair'

def compare(left, right, und, emit):
    groups=defaultdict(lambda: [[],[]])
    for side,(arch,d,other) in enumerate((('x86',left,right),('x64',right,left))):
        for name,count in d.items():
            key,row=classify(name,arch,und)
            row.update(count=count,also_raw_on_other=name in other)
            groups[key][side].append(row)
    categories=defaultdict(Counter)
    totals=[0,0]
    for key,(ls,rs) in sorted(groups.items()):
        ls.sort(key=lambda x:x['raw'])
        rs.sort(key=lambda x:x['raw'])
        status=pair_class(key,ls,rs)
        counter=categories[status]
        counter.update(groups=1,x86=len(ls),x64=len(rs))
        emit({'status':status,'scope':key[0],'kind':key[1],'key':key[2],'x86':ls,'x64':rs})
        totals[0]+=len(ls)
        totals[1]+=len(rs)
    assert totals==[len(left),len(right)]
    same=set(left)&set(right)
    return {'raw_totals':dict(zip(('x86','x64'),totals)),
            'exact_raw':{'shared':len(same),'only_x86':len(left)-len(same),'only_x64':len(right)-len(same)},
            'categories':dict(categories)}

def load_report(path,arch):
    content=path.read_bytes()
    d=json.loads(content)
    if d.get('target')!=TARGETS[arch] or d.get('mode')!='strict Windows executable link':
        raise ValueError(f'Expected {arch} strict Windows executable link report: {path}')
    for k in SETS:
        if not isinstance(d.get(k),dict):
            raise ValueError('missing name-count dictionary: '+k)
    return d,hashlib.sha256(content).hexdigest()

def run(x86,x64,out):
    left,h1=load_report(x86,'x86')
    right,h2=load_report(x64,'x64')
    und=Undecorator()
    out.mkdir(parents=True,exist_ok=False)
    summary={'format':1,'baseline_sha256':{'x86':h1,'x64':h2},
             'semantics':'Spellings, not source identities or proof of a provider. Mutable ABI widths, typedefs, implicit conventions and C linkage require separate evidence. One-sided spellings are not automatically architecture-specific code.'}
    for name in SETS:
        with (out/(name+'.jsonl.gz')).open('wb') as output:
            with gzip.GzipFile(fileobj=output,mode='wb',mtime=0,compresslevel=5) as gz:
                def emit(row):
                    gz.write((json.dumps(row,sort_keys=True,separators=(',',':'))+'\n').encode('ascii'))
                summary[name]=compare(left[name],right[name],und,emit)
    (out/'summary.json').write_text(json.dumps(summary,indent=2,sort_keys=True)+'\n',encoding='utf-8')
    return summary

if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('x86',type=Path)
    ap.add_argument('x64',type=Path)
    ap.add_argument('new_output',type=Path)
    args=ap.parse_args()
    print(json.dumps(run(args.x86,args.x64,args.new_output),indent=2,sort_keys=True))
