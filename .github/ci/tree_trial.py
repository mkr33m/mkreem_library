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


import statistics, shutil, hashlib, concurrent.futures
pool=concurrent.futures.ThreadPoolExecutor(3)
w=Path(os.environ["RUNNER_TEMP"])/"cases"
w.mkdir()
def gen(i):
    p=tasks[i]
    folder=w/p
    folder.mkdir(exist_ok=True)
    paths=['common/random.h','tree/'+p+'/gen/toptree.hpp','tree/'+p+'/gen/almost_line.cpp','tree/'+p+'/gen/max_random.cpp','tree/'+p+'/hash.json']
    for path in paths:
        name=folder/Path(path).name
        subprocess.run(['curl','-fsSL','--retry','3','https://raw.githubusercontent.com/yosupo06/library-checker-problems/3fa0e478c1440b8cf2c0c119a49c3bca70b1cfb8/'+path,'-o',str(name)],check=True)
    (w/('params'+str(i)+'.h')).write_text('#define N_AND_Q_MAX 200000\n#define A_AND_X_MIN 0LL\n#define A_AND_X_MAX 1000000000LL\n#define MOD 998244353LL\n')
    os.replace(w/('params'+str(i)+'.h'),w/'params.h')
    files=[]
    for stem in ['almost_line','max_random']:
        subprocess.run(['g++','-std=c++17','-O2','-I.',stem+'.cpp','-o','gen'],check=True,cwd=folder)
        name=stem+'_00.in'
        with (folder/name).open('wb') as out:
            subprocess.run(['./gen','0'],stdout=out,cwd=folder,check=True)
        expected=json.loads((folder/'hash.json').read_text())
        assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==expected[name]
        files.append(folder/name)
    return files
def compile_code(s,exe,flags=[]):
    subprocess.run(['g++','-x','c++','-std=c++23','-O2','-march=native','-DNDEBUG','-DEVAL','-DONLINE_JUDGE',*flags,'-o',str(exe),'-'],input=s.encode(),check=True)
def time_all(exes,files,repeat=3):
    for f in files:
        expected=json.loads((f.parent/'hash.json').read_text())[f.stem+'.out']
        ms={k:[] for k in exes}
        for j in range(repeat):
            for k in list(exes)[::(1 if j%2==0 else -1)]:
                with f.open('rb') as src:
                    start=time.perf_counter()
                    z=subprocess.run([str(exes[k])],stdin=src,capture_output=True,timeout=6,check=True)
                    elapsed=round((time.perf_counter()-start)*1000,2)
                if z.stderr:print(k,z.stderr.decode()[:220])
                assert hashlib.sha256(z.stdout).hexdigest()==expected,(k,f)
                ms[k].append(elapsed)
        print(f.parent.name, f.name,'ms', {k:statistics.median(v) for k,v in ms.items()})
fs=[pool.submit(gen,i) for i in range(3)]
for i in range(3):
    files=fs[i].result()
    s=bundle(Path('tests/verify/offline_dynamic_tree')/(tasks[i]+'.test.cpp'))
    s='#include <cstdio>\n#include <ctime>\n'+s.replace('int main() {','int main(){ auto start=clock();auto lap=[&](){auto end=clock();std::fprintf(stderr,"%.2f ", (end-start)*1000./CLOCKS_PER_SEC);start=end;};').replace('    while (q--)','    lap();while (q--)').replace(' : tree.solve())',' : answers)').replace('    for (auto x : answers)','    lap();auto answers=tree.solve();lap();for (auto x : answers)').replace('    for (auto f : answers)','    lap();auto answers=tree.solve();lap();for (auto f : answers)').replace('Layout layout(*this);','auto tik=clock();Layout layout(*this); std::fprintf(stderr,"layout %.2f ",(clock()-tik)*1000./CLOCKS_PER_SEC);').replace('Path path(layout.line, values, layout.changes);','auto cur=clock(); Path path(layout.line, values, layout.changes);std::fprintf(stderr,"path %.2f ",(clock()-cur)*1000./CLOCKS_PER_SEC);')
    s=s.rstrip()[:-1]+'lap();}'
    compile_code(s,w/'full',['-O3'])
    time_all({'full':w/'full'},files,2)
import subprocess
for name in ['link_cut_tree','offline_dynamic_tree']:
    for opts in ['clang++ -std=c++20 -O3 -DNDEBUG','g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all']:
        print(name,opts)
        subprocess.run(opts.split()+['-Wall','-Wextra','-Werror','tests/'+name+'.cpp','-o','/tmp/x'],check=True)
        subprocess.run(['/tmp/x'],check=True)
        print('ok')
