"""Per-commit source counters from Git blobs, not from the current working tree."""
import subprocess
from reports import ROOT, git
from analysis import patterns, metrics, supported


def tree(rev):
    raw = git('ls-tree','-rz',rev,'--','src','include')
    for item in raw.split('\0'):
        if item:
            meta,path = item.split('\t',1)
            if supported(path):
                yield path,meta.split()[2]


def changes(start, end):
    log = git('log','--first-parent','--diff-merges=first-parent','--raw','--no-renames',
              '--no-abbrev','--format=@%H','-z',start+'..'+end,'--','src','include')
    items = iter(log.split('\0'))
    for raw in items:
        key = raw.strip()
        if key.startswith('@'):
            commit = key[1:]
        elif key.startswith(':'):
            path = next(items)
            if supported(path):
                yield commit,path,*key.split()[2:4]


def trends(history, cache):
    """Work backwards across the first-parent chain, counting each blob once."""
    records = [h for h in history if h.get('sha')]
    if not records:
        return
    final = records[-1]['sha']
    first = records[0]['sha']
    diffs = list(changes(first,final))
    initial = list(tree(final))
    bycommit = {}
    for sha,path,old,new in diffs:
        bycommit.setdefault(sha,[]).append((path,old,new))
    needed = {(p,obj) for p,obj in initial}
    needed.update((p,h) for _,p,old,new in diffs for h in (old,new))
    missing = {h for p,h in needed if h.strip('0') and h not in cache}
    # Send one request per read to avoid blocking either end of the pipe.
    if missing:
        with subprocess.Popen(['git','cat-file','--batch'],cwd=ROOT,stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE) as pipe:
            for sha in sorted(missing):
                pipe.stdin.write((sha+'\n').encode())
                pipe.stdin.flush()
                header = pipe.stdout.readline().split()
                if len(header)!=3 or header[1]!=b'blob':
                    raise ValueError('Cannot read source blob '+sha)
                content = pipe.stdout.read(int(header[2]))
                if pipe.stdout.read(1)!=b'\n':
                    raise ValueError('Short Git blob')
                cache[sha]=[len(p.findall(content.decode('latin1'))) for p in patterns]
            pipe.stdin.close()
    total = [0]*len(patterns)
    def count(path, sha, factor):
        if sha.strip('0'):
            for i,v in enumerate(metrics(path,cache[sha])):
                total[i] += factor*v
    for p,sha in initial:
        count(p,sha,1)
    chain = git('rev-list','--first-parent',first+'..'+final).splitlines()+[first]
    mapped = {r['sha']:r for r in records}
    if [sha for sha in reversed(chain) if sha in mapped] != [r['sha'] for r in records]:
        raise ValueError('Accepted commits are not in first-parent order')
    for sha in chain:
        if sha in mapped:
            mapped[sha]['audit']=total.copy()
        for p,old,new in bycommit.get(sha,[]):
            count(p,new,-1)
            count(p,old,1)
