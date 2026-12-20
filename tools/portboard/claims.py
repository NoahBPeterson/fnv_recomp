"""Local advisory work queue shared by Git worktrees; no source edits."""
from contextlib import closing
from pathlib import Path
import re
import sqlite3
import time
from reports import git

TTL = 7 * 86400


def database():
    common = Path(git('rev-parse','--path-format=absolute','--git-common-dir'))
    return common / 'portboard' / 'queue.sqlite3'


def field(value, limit=300):
    if not isinstance(value, str) or len(value)>limit or not value.strip() or not value.isprintable():
        raise ValueError('A non-empty, plain text field is required')
    return value.strip()


def identity(path='', address='', symbol=''):
    if any(not isinstance(v,str) for v in (path,address,symbol)):
        raise ValueError('Claim fields must be text')
    keys = []
    if path:
        path = field(path, 512).replace('\\','/')
        if not path.startswith(('src/','include/')) or any(x in ('', '.', '..') for x in path.split('/')) or ':' in path:
            raise ValueError('Select a repository path in src/ or include/')
        keys.append('file:'+path.casefold())
    if address:
        if not re.fullmatch(r'(?:0x)?[0-9a-f]{1,8}',field(address),re.I):
            raise ValueError('Use a Win32 hexadecimal address')
        address = f'0x{int(address,16):08x}'
        keys.append('pc:'+address)
    if symbol:
        symbol = field(symbol,4096)
        keys.append('name:'+symbol)
    if not keys:
        raise ValueError('Choose a file, PC address or symbol')
    return path, address, symbol, keys


def queue(action='list', *, db=None, at=None, **data):
    db = db or database()
    db.parent.mkdir(exist_ok=True,parents=True)
    clock = int(time.time()) if at is None else at
    with closing(sqlite3.connect(db, timeout=5)) as c, c:
        c.row_factory = sqlite3.Row
        c.execute('BEGIN IMMEDIATE')
        c.execute("""CREATE TABLE IF NOT EXISTS tasks (
            id INTEGER PRIMARY KEY, owner TEXT, task TEXT, path TEXT, address TEXT,
            symbol TEXT, updated INTEGER, status TEXT)""")
        c.execute('CREATE TABLE IF NOT EXISTS locks (token TEXT PRIMARY KEY, id INTEGER)')
        c.execute("UPDATE tasks SET status='expired' WHERE updated<=? AND status='active'",(clock-TTL,))
        c.execute("DELETE FROM locks WHERE id IN (SELECT id FROM tasks WHERE status='expired')")
        if action=='claim':
            owner = field(data.get('owner'),60)
            path, address, symbol, keys = identity(*(data.get(k,'') for k in ('path','address','symbol')))
            task = field(data.get('task') or 'Investigate')
            for key in keys:
                row = c.execute('SELECT id,owner FROM locks JOIN tasks USING(id) WHERE token=?',(key,)).fetchone()
                if row:
                    raise ValueError(f"Already claimed by {row['owner']} (#{row['id']})")
            i = c.execute("INSERT INTO tasks VALUES (NULL,?,?,?,?,?,?,'active')",
                          (owner,task,path,address,symbol,clock)).lastrowid
            c.executemany('INSERT INTO locks VALUES (?,?)', ((key,i) for key in keys))
        elif action in ('release','done','renew'):
            owner, i = field(data.get('owner'),60), int(data.get('id',0))
            status = {'renew':'active','done':'done','release':'released'}[action]
            cur = c.execute("UPDATE tasks SET status=?, updated=? WHERE id=? AND owner=? AND status='active'",
                            (status,clock,i,owner))
            if not cur.rowcount:
                raise ValueError('Check claim owner and ID; this task may no longer be active')
            if action!='renew':
                c.execute('DELETE FROM locks WHERE id=?',(i,))
        elif action != 'list':
            raise ValueError('Unknown action')
        return [dict(row,expires=row['updated']+TTL) for row in c.execute(
            """SELECT * FROM tasks WHERE status='active' OR id IN
               (SELECT id FROM tasks WHERE status!='active' ORDER BY updated DESC,id DESC LIMIT 60)
               ORDER BY updated DESC,id DESC""")]
