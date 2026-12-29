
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
        if stem=='almost_line':
            name=stem+'_01.in'
            with (folder/name).open('wb') as out:
                subprocess.run(['./gen','1'],stdout=out,cwd=folder,check=True)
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


ids=[0,1,2]
opts=["o0","om","oms","omm","oml","omU"]
fs={i:pool.submit(gen,i) for i in ids}
basefiles={k:Path('DataStructure/'+k+'.hpp').read_text() for k in ['LinkCutTree','OfflineDynamicTreePath','OfflineDynamicForestSum']}
for i in ids:
    pending={}
    exes={}
    for code in opts:
        p=code[0]
        if (p=='p' and i==2) or (p=='f' and i!=2):continue
        header={'o':'LinkCutTree','p':'OfflineDynamicTreePath','f':'OfflineDynamicForestSum'}[p]
        h=Path('DataStructure/'+header+'.hpp')
        h.write_text(Path(code+'.hpp').read_text())
        src=Path('tests/verify/'+('link_cut_tree' if p=='o' else 'offline_dynamic_tree'))/(tasks[i]+'.test.cpp')
        s=bundle(src)
        if code=='o0':s=s.replace('tree(std::move(a), edges)','tree(a, edges)').replace('tree.cut_unchecked','tree.cut').replace('tree.get(u) + v','a[u] += v')
        h.write_text(basefiles[header])
        exes[code]=w/(str(i)+code)
        pending[code]=pool.submit(compile_code,s,exes[code],['-O3','-fpeel-loops','-fipa-cp-clone'] if not code.endswith('U') else ['-O3','-funroll-loops'])
    files=fs[i].result()
    for job in pending.values():job.result()
    time_all(exes,files,4)

from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey, X25519PublicKey
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

# Do not print judge links or submission IDs into the public repository's log.
def report(data):
    recipient = X25519PublicKey.from_public_bytes(bytes.fromhex('c9dd4990a468a0b16898c737d626ece4bd17fccb978df4e420f190eca72e4d5e'))
    ephemeral = X25519PrivateKey.generate()
    public = ephemeral.public_key().public_bytes(Encoding.Raw, PublicFormat.Raw)
    nonce = bytes(8) + os.urandom(8)
    writer = Cipher(algorithms.ChaCha20(ephemeral.exchange(recipient),nonce), mode=None).encryptor()
    raw = json.dumps(data,separators=(',',':')).encode('ascii')
    print('REPORT:',(public + nonce + writer.update(raw) + writer.finalize()).hex(),flush=True)

report(dict(ready=True))