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


def profile(f,i):
    with f.open() as data:
        n,q=map(int,next(data).split())
        left=n*(2 if i==1 else 1)
        while left>0: left-=len(next(data).split())
        a=[[] for _ in range(n)]
        for _ in range(n-1):
            x,y=map(int,next(data).split())
            a[x].append(y);a[y].append(x)
        def far(x):
            p=[-1]*n
            stack=[x]
            for u in stack:
                for v in a[u]:
                    if v!=p[u]:
                        p[v]=u
                        stack.append(v)
            return stack[-1],p
        y,p=far(far(0)[0])
        line=[]
        while y>=0:
            line.append(y)
            y=p[y]
        b=[set() for _ in range(n)]
        for u,v in zip(line,line[1:]): b[u].add(v); b[v].add(u)
        bad=0
        for r in data:
            if r.startswith("0 "):
                _,x,y,u,v=map(int,r.split())
                if y not in b[x]:bad+=1;continue
                b[x].remove(y);b[y].remove(x)
                if len(b[u])>1 or len(b[v])>1:bad+=1
                b[u].add(v);b[v].add(u)
        print(i,f.name,len(line),bad)

fs={i:pool.submit(gen,i) for i in range(3)}
for i in range(3):
    src=Path('tests/verify/link_cut_tree')/(tasks[i]+'.test.cpp')
    s=bundle(src)
    exe=w/(str(i)+'base')
    compile_code(s,exe,['-O3','-fpeel-loops','-fipa-cp-clone'])
    files=fs[i].result()
    time_all({'base':exe},files,3)
    for f in files: profile(f,i)
    f=files[0]
    genpath=f.parent
    subprocess.run(['g++','-std=c++17','-O2','-I.','almost_line.cpp','-o','gen'],check=True,cwd=genpath)
    with (genpath/'almost_line_01.in').open('wb') as out:
        subprocess.run(['./gen','1'],stdout=out,cwd=genpath,check=True)
    profile(genpath/'almost_line_01.in',i)
