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

def build():
    sources = {}
    with tempfile.TemporaryDirectory() as d:
        for i, task in enumerate(tasks):
            s = bundle(Path('tests/verify/link_cut_tree') / (task+'.test.cpp'))
            assert not re.search('copyright|license|spdx|©|著作権', s, re.I)
            s = re.sub(r'//[^\n]*', '', s)
            s = '#define NDEBUG\n' + '\n'.join(x.rstrip() for x in s.splitlines() if x.strip()) + '\n'
            assert s.isascii() and len(s) < 1000000
            assert not re.search(r'github|/home/|/Users/|__FILE__|#\s*line\b|#\s*include\s*"|https?:|@|\\\\|[mM][kK][rR]', s, re.I)
            exe = d + '/a'
            subprocess.run(['g++','-x','c++','-std=c++23','-O2','-march=native','-DONLINE_JUDGE','-DEVAL','-o',exe,'-'],input=s.encode(),check=True)
            data, ans = [
                ('3 5\n1 2 4\n0 1\n1 2\n2 0 2\n1 1 5\n2 1 2\n0 0 1 0 2\n2 0 2\n', [7,11,5]),
                ('3 5\n2 1\n3 2\n1 1\n0 1\n1 2\n2 0 2 1\n2 2 0 1\n1 1 1 0\n0 0 1 0 2\n2 0 1 3\n', [12,17,8]),
                ('3 5\n1 2 4\n0 1\n1 2\n2 1 0\n1 1 5\n2 1 2\n0 0 1 0 2\n2 2 0\n', [6,8,11])][i]
            result = subprocess.check_output([exe], input=data.encode(), timeout=5)
            assert list(map(int,result.split())) == ans
            sources[task] = s
    return sources

build()
print("C++23 checks passed")
for task in tasks:
    r = query(task, 0, 1)
    assert r["count"] and r["submissions"][0]["problem_name"]==task
print("Read-only checks passed")
from cryptography.hazmat.primitives.asymmetric import x25519
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms
