import sys, re, json, tempfile, subprocess, time, os
from pathlib import Path
from urllib.request import Request, urlopen
from urllib.parse import urlencode
from urllib.error import HTTPError

sys.path.insert(0, str(Path('tools').resolve()))
from submission import bundle
base = 'https://v3.api.judge.yosupo.jp'
tasks = ['dynamic_tree_vertex_' + suffix for suffix in (
    'add_path_sum', 'set_path_composite', 'add_subtree_sum')]

def api(path, payload=None):
    data = None if payload is None else json.dumps(payload).encode()
    req = Request(base + path, data=data, headers={'Content-Type':'application/json', 'Accept':'application/json'})
    for delay in ([0] if data else [0,2,5]):
        time.sleep(delay)
        try:
            with urlopen(req, timeout=30) as resp:
                return json.load(resp)
        except Exception:
            if data or delay == 5:
                raise

def query(task, skip=0, limit=1000):
    return api('/submissions?' + urlencode(dict(problem=task,status='AC',order='+time',limit=limit,skip=skip)))


for sid in [427270,427266]:
    s=api('/submissions/'+str(sid))['source']
    st=0
    for row in s.splitlines():
        if 'class Rope' in row or 'class Offline' in row: st=1
        if 'class Tree' in row: st=0
        if 'FastInput' in row or 'fast_io' in row or 'fastio' in row:break
        if not st: continue
        row=row.strip()
        if re.match(r'^(class |struct |//|[\w:<>, &*]+ +\w+\([^;]*\)\s*(const)?\s*\{|static constexpr)',row) and not re.match(r'(if |for |while |else |switch )',row):print(row[:120])
