"""Serve Portboard locally, inspect the linker gate, or coordinate tasks."""
import argparse
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
from itertools import islice
from urllib.request import urlopen
import sys
import threading
import time
from urllib.parse import parse_qs, urlsplit
import webbrowser

from claims import queue, database
from reports import HERE, ROOT, coverage, delta, git, read, strict, commits, rows
from snapshot import OUT, refresh, write

SAVED = HERE/'checkpoint.json'
ASSETS = {'/':('index.html','text/html'),'/style.css':('style.css','text/css'),
          '/board.js':('board.js','text/javascript')}
FILTERS = {'all':lambda t:True,'startup':lambda t:t['startup'],'duplicates':lambda t:t['duplicate'],
           'single':lambda t:t['unique'],'missing':lambda t:not t['duplicate']}


def search(tasks, q='', group='all', kind='', page='1', path=''):
    if group not in FILTERS:
        raise ValueError('Unknown filter')
    page = max(1,int(page))
    term = q.strip().casefold()
    def keep(t):
        if not FILTERS[group](t) or (kind and t['kind']!=kind) or (path and path not in t['files']):
            return False
        return not term or term in t['search']
    size = 25
    matches = [t for t in tasks if keep(t)]
    return dict(total=len(matches), size=size, page=page,
                items=[{k:v for k,v in t.items() if k!='search'} for t in matches[(page-1)*size:page*size]])


def index_token():
    return (OUT/'summary.json').stat().st_mtime_ns if (OUT/'summary.json').is_file() else None


def available(lane, prefix, least):
    """Rank unreserved files or single-provider leads, never assign them automatically."""
    s = read(OUT/'summary.json')
    idx = read(OUT/'index.json')
    if s['generated']!=idx['generated']:
        raise ValueError('Refresh still in progress')
    locks = [t for t in queue() if t['status']=='active']
    paths = {t['path'].casefold() for t in locks if t['path']}
    addresses = {t['address'] for t in locks if t['address']}
    symbols = {t['symbol'] for t in locks if t['symbol']}
    prefix = prefix.replace('\\','/').casefold()
    if lane=='leads':
        for item in idx['tasks']:
            if not item['unique'] or item['address'] in addresses or item['name'] in symbols:
                continue
            files = item['files']
            if any(f.casefold() in paths for f in files):
                continue
            if prefix and not any(f.casefold().startswith(prefix) for f in files):
                continue
            yield dict(address=item['address'],symbol=item['name'],candidate=item['candidates'][0],
                       mentions=item['hits'],files=files)
    else:
        col = list(map(str.lower,s['categories'])).index(lane)
        for item in sorted(idx['sources'],key=lambda r:r['counts'][col],reverse=not least):
            path = item['path'].casefold()
            if item['counts'][col] and path.startswith(prefix) and path not in paths:
                yield dict(path=item['path'],module=item['module'],signals=item['counts'][col])


def checkpoint():
    s = read(OUT/'summary.json')
    if s['history'][-1].get('sha')!=s['head']:
        raise ValueError('Measure and commit the accepted checkpoint before export')
    # No local object paths, queue, or worktree state.
    s.pop('recent')
    write(SAVED, s)
    print('Updated',SAVED)


class Board:
    def __init__(self, args):
        self.args = args
        self.db = database()
        self.lock = threading.Lock()
        self.busy = self.error = None
        self.live = {}
        self.ready = 0
        self.refresh_needed = False
        self.load()

    def load(self):
        stamp = index_token()
        if stamp:
            s = read(OUT/'summary.json')
            index = read(OUT/'index.json')
            if s['generated']!=index['generated']:
                raise ValueError('Incomplete index. Run refresh again.')
            for t in index['tasks']:
                t['search'] = ' '.join([t['name'], t['address'], *t['files'],
                                        *(v[0] for v in t['candidates'])]).casefold()
        else:
            s = read(SAVED)
            index = dict(tasks=[],sources=[])
        self.loaded = (stamp,s,index)

    def update(self, reload_only=False):
        with self.lock:
            if self.busy:
                return
            self.busy, self.error = True, None
        def run():
            try:
                if not reload_only:
                    build(self.args)
                self.load()
            except Exception as e:
                self.error = str(e)
            finally:
                self.busy = False
        threading.Thread(target=run,daemon=True).start()

    def state(self):
        stamp, s, _ = self.loaded
        if stamp!=index_token() and not self.error:
            self.update(True)
        with self.lock:
            if time.monotonic() >= self.ready:
                head = git('rev-parse','HEAD')
                if head != self.live.get('current'):
                    ledger = rows((ROOT/'WIN32_LINK_PROGRESS.md').read_text(encoding='utf-8'))
                    self.refresh_needed = bool(stamp and ledger and ledger[-1]['key']!=s['history'][-1]['key'])
                    self.live = dict(current=head, branch=git('branch','--show-current'), recent=commits([]))
                self.ready = time.monotonic()+8
        if self.refresh_needed and not self.busy:
            self.refresh_needed=False
            self.update()
        return dict(s, **self.live, instance=instance(), busy=self.busy, error=self.error, saved=not stamp,
                    claims=queue(db=self.db))

    def get(self, route, params):
        if route=='/api/state':
            return self.state()
        _,_,idx = self.loaded
        if route=='/api/tasks':
            return search(idx['tasks'],**{k:v[0] for k,v in params.items()
                                         if k in ('q','group','page','kind','path')})
        if route=='/api/sources':
            return idx['sources']
        raise ValueError('Unknown route')

    def post(self, route, data):
        if route=='/api/refresh':
            self.update()
            return dict(busy=True)
        if route in ('/api/claim','/api/release','/api/renew','/api/done'):
            return queue(route[5:],db=self.db,**{k:v for k,v in data.items()
                                              if k in ('id','task','owner','symbol','path','address')})
        raise ValueError('Unknown route')


class Handler(BaseHTTPRequestHandler):
    def send(self, body, mime='application/json', code=200):
        self.send_response(code)
        self.send_header('Content-Type',mime+'; charset=utf-8')
        self.send_header('X-Content-Type-Options','nosniff')
        self.send_header('Cache-Control','no-store')
        self.send_header('Content-Length',str(len(body)))
        self.send_header('Content-Security-Policy',"default-src 'self'; style-src 'self' 'unsafe-inline'; "
                         "img-src 'self' data:; frame-ancestors 'none'; base-uri 'none'; form-action 'self'")
        self.end_headers()
        self.wfile.write(body)

    def handle_board(self):
        b = self.server.board
        origin = 'http://127.0.0.1:'+str(self.server.server_port)
        allowed = self.headers.get('Host')==origin[7:] and self.headers.get('Origin',origin)==origin
        if self.command=='POST':
            # Closing a socket with unread POST bytes can reset the connection
            # on Windows before the client receives our 403. Drain only small,
            # bounded bodies; never parse or dispatch an untrusted request.
            size = self.headers.get('Content-Length','')
            length = int(size) if size.isascii() and size.isdecimal() and len(size)<=5 else 0
            if not 0 < length <= 16384:
                return self.send_error(400 if allowed else 403)
            self.connection.settimeout(5)
            body = self.rfile.read(length)
        if not allowed:
            return self.send_error(403)
        p = urlsplit(self.path)
        if self.command=='GET':
            if p.path in ASSETS:
                name, mime = ASSETS[p.path]
                return self.send((HERE/name).read_bytes(),mime)
            if not p.path.startswith('/api/'):
                return self.send_error(404)
            result = b.get(p.path, parse_qs(p.query))
        else:
            if not (len(body)==length and self.headers.get('X-Portboard')=='1'
                    and self.headers.get_content_type()=='application/json'):
                return self.send_error(400)
            data = json.loads(body)
            if not isinstance(data,dict):
                raise ValueError('JSON object required')
            result = b.post(p.path, data)
        self.send(json.dumps(result).encode())

    def do_GET(self):
        try:
            self.handle_board()
        except (ValueError,TypeError,OSError) as e:
            self.send(json.dumps(dict(error=str(e))).encode(),code=400)

    do_POST = do_GET

    def log_message(self,*args):
        pass


def build(args):
    return refresh(args.bs, args.ni, not args.no_scan)


def gate(before,after):
    left, prev = strict(before)
    right, curr = strict(after)
    if coverage(left)!=coverage(right):
        raise ValueError('Object coverage changed; inspect manually')
    diff = delta(prev,curr)
    print(json.dumps(diff,indent=2))
    return int(any(d['added'] for d in diff.values()))


def instance():
    import hashlib
    return hashlib.sha256(str(ROOT).encode()).hexdigest()[:20]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command',required=True)
    for cmd in ('serve','refresh'):
        p = sub.add_parser(cmd)
        p.add_argument('--bs',type=Path)
        p.add_argument('--ni',type=Path)
        p.add_argument('--no-scan',action='store_true',help='Omit compiled-provider evidence')
        if cmd=='serve':
            p.add_argument('--port',type=int,default=8765)
            p.add_argument('--open',action='store_true')
    sub.add_parser('export')
    p = sub.add_parser('next')
    p.add_argument('lane',choices=['readability','types','placement','naming','integration','leads'])
    p.add_argument('--prefix',default='')
    p.add_argument('--top',type=int,default=10)
    p.add_argument('--least',action='store_true')
    p = sub.add_parser('check')
    p.add_argument('before',type=Path)
    p.add_argument('after',type=Path)
    for cmd in ('list','claim','renew','release','done'):
        p = sub.add_parser(cmd)
        if cmd!='list':
            p.add_argument('--owner',required=True)
            if cmd=='claim':
                p.add_argument('--file',dest='path',default='')
                p.add_argument('--symbol',default='')
                p.add_argument('--address',default='')
                p.add_argument('--task',required=True)
            else:
                p.add_argument('id',type=int)
    a = parser.parse_args()
    if a.command=='next':
        print(json.dumps(list(islice(available(a.lane,a.prefix,a.least),a.top)),indent=2))
        return
    if a.command=='check':
        return gate(a.before,a.after)
    if a.command=='refresh':
        build(a)
    elif a.command=='export':
        checkpoint()
    elif a.command=='serve':
        url = f'http://127.0.0.1:{a.port}/'
        if a.open:
            try:
                with urlopen(url+'api/state',timeout=3) as f:
                    if json.load(f).get('instance')==instance():
                        webbrowser.open(url)
                        return
            except (ValueError,OSError):
                pass
        with ThreadingHTTPServer(('127.0.0.1',a.port),Handler) as server:
            server.board = Board(a)
            print('Win32 Portboard:',url, flush=True)
            if a.open:
                webbrowser.open(url)
            server.serve_forever()
    else:
        opts = vars(a)
        print(json.dumps(queue(opts.pop('command'),**opts),indent=2))


if __name__=='__main__':
    try:
        sys.exit(main())
    except KeyboardInterrupt:
        pass
    except (OSError,ValueError,KeyError) as error:
        sys.exit(str(error))
