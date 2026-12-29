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
for i,task in enumerate(tasks):
    board=query(task,limit=15)['submissions']
    print('lead times',task,[(r["lang"],round(r['time']*1000)) for r in board[:10]])
    for lang in ['cpp','rust']:
        r=next(t for t in board if t['lang']==lang)
        d=api("/submissions/"+str(r["id"]))
        s=d['source']
        # Only identify the data structures used by the fastest entries.
        matches=re.findall(r'\b(?:fn|struct|class|int|void|bool|inline|impl|constexpr|auto)\s+(\w+)\s*(?:\(|\{|[<:=])',s)
        hints=[m for m in matches if re.search("rout|rope|treap|path|core|link|tree|block|join|relink|forest|fold|access|term|parent|revers|walk|cut|blk|chunk|rebuild|branch|rot|chain|edge|spine|cluster|splay|split|balance|root|node|segment|part|seq|compress|leaf|sum|pend|merge",m,re.I)]
        print(lang,list(dict.fromkeys(hints))[:75])
        print('top cases',sorted([(c['time'],c['case']) for c in d['case_results']],reverse=True)[:3])
        time.sleep(.4)
    src=bundle(Path('tests/verify/offline_dynamic_tree')/(task+'.test.cpp'))
    src='#include <ctime>\n#include <cstdio>\n'+src.replace('int main() {','int main() { auto stamp = [](){fprintf(stderr,"%d ",int(clock()));};stamp();').replace("    while (q--)","    stamp();while(q--)").replace(" : tree.solve())"," : answers)").replace("    for (auto x : answers)", "    stamp();auto answers=tree.solve();stamp();for (auto x : answers)").replace("    for (auto f : answers)", "    stamp();auto answers=tree.solve();stamp();for (auto f : answers)")
    if i==2:
        for target in ['std::vector<int> left(n)','dfs(dfs, 0, k, a, 0);','std::vector<T> a, out(k);']:
            src=src.replace(target,'fprintf(stderr,"%d ",int(clock()));'+target)
    compile_code(src,w/'diag',['-O3'])
    time_all({'cumulative us':w/'diag'},fs[i].result(),2)
