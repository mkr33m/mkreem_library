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

def build():
    sources = {}
    with tempfile.TemporaryDirectory() as d:
        for i, task in enumerate(tasks):
            if i not in [0,2]:continue
            s = bundle(Path('tests/verify/link_cut_tree') / (task+'.test.cpp'))
            assert not re.search('copyright|license|spdx|©|著作権', s, re.I)
            s = re.sub(r'//[^\n]*', '', s)
            s = '#pragma GCC optimize("O3,inline-functions,inline-small-functions,inline-functions-called-once,unswitch-loops,peel-loops,ipa-cp-clone")\n#define NDEBUG\n' + '\n'.join(x.rstrip() for x in s.splitlines() if x.strip()) + '\n'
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


import hashlib
h=Path('DataStructure/LinkCutTree.hpp')
head=h.read_text()
after=build()
h.write_text(Path('obase.hpp').read_text())
before=build()
h.write_text(head)
for task in before:
    blobs=[]
    for s in [before[task],after[task]]:
        exe=Path(os.environ['RUNNER_TEMP'])/'compiled'
        subprocess.run(['g++','-x','c++','-std=c++23','-O2','-march=native','-DONLINE_JUDGE','-DEVAL','-o',str(exe),'-'],input=s.encode(),check=True)
        subprocess.run(['objcopy','-O','binary','--only-section=.text',str(exe),str(exe)+'.bin'],check=True)
        blobs.append(Path(str(exe)+'.bin').read_bytes())
    print(task,'same executable code',blobs[0]==blobs[1],list(map(len,blobs)))
