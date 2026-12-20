"""Export the public, read-only Portboard for the Win32 branch. Never publishes."""
import gzip
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
from tempfile import mkdtemp
from reports import HERE, git, read
from snapshot import OUT

BRANCH = 'win32/gamebryo-integration-20261219'


def encode(value):
    return json.dumps(value, separators=(',',':'), ensure_ascii=True).encode()


def validate(payload):
    if re.search(rb'(?i)(?:\b[A-Z]:[/\\]|/users/|/home/|localhost|127\.0\.0\.1|'
                 rb'github_pat_|gh[pousr]_[A-Za-z0-9]{18}|-----BEGIN [^"]*PRIVATE KEY)',payload):
        raise ValueError('Possible private data in exported fields')


def export():
    data = read(HERE/'checkpoint.json')
    if data['branch']!=BRANCH or data['head']!=data['history'][-1]['sha']:
        raise ValueError('Export a measured Win32 checkpoint first')
    idx = read(OUT/'index.json')
    if data['generated']!=idx['generated']:
        raise ValueError('Re-export the matching checkpoint before publishing')
    tracked=set(git('ls-tree','-rz','--name-only',data['head'],'--','src','include').split('\0'))
    files=[]
    lookup={}
    for f in idx['sources']:
        path=f['path']
        if path not in tracked or not path.startswith(('src/','include/')) or '..' in PurePosixPath(path).parts:
            raise ValueError('Only paths tracked at the measured commit may be published: '+path)
        lookup[path]=len(files)
        files.append({k:f[k] for k in ('path','module','counts')})
    tasks=[]
    for t in idx['tasks']:
        flags=int(t['unique'])+2*int(t['startup'])+4*int(t['duplicate'])
        for _,providers in t['candidates']:
            if any('/' in p or '\\' in p or not p.lower().endswith('.obj') for p in providers):
                raise ValueError('Provider must be a bare object name')
        tasks.append([t['name'],t['kind'],t['address'],flags,t['hits'],
                      [lookup[path] for path in t['files']],t['candidates'],t['total']])
    last=data['history'][-1]
    if (len(tasks)!=last['missing']+last['duplicates'] or len(files)!=data['files']
            or sum(bool(t[3]&1) for t in tasks)!=data['candidates']):
        raise ValueError('Unexpected index coverage')
    names=encode(tasks)
    paths=encode(files)
    validate(names)
    validate(paths)
    data['publicFiles']='files-'+hashlib.sha256(paths).hexdigest()[:12]+'.json'
    data['publicNames']='names-'+hashlib.sha256(names).hexdigest()[:12]+'.bin'
    validate(encode(data))
    out = Path(mkdtemp(dir=OUT,prefix='site-'))
    (out/data['publicFiles']).write_bytes(paths)
    (out/data['publicNames']).write_bytes(gzip.compress(names,compresslevel=6,mtime=0))
    (out/'checkpoint.json').write_bytes(encode(data))
    html = (HERE/'index.html').read_text(encoding='utf-8')
    html = html.replace('href="/style.css"','href="./style.css"').replace(
        '<script defer src="/board.js"></script>',
        '<script defer src="./public.js"></script>\n<script defer src="./board.js"></script>')
    if 'public.js' not in html:
        raise ValueError('Unexpected dashboard template')
    html = html.replace('<title>Win32','<title>Fallout: New Vegas · Win32')
    (out/'index.html').write_text(html,encoding='utf-8')
    for name in ('board.js','public.js','style.css'):
        (out/name).write_bytes((HERE/name).read_bytes())
    (out/'.nojekyll').touch()
    print(out)


if __name__=='__main__':
    export()
