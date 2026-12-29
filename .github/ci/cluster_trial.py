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

def build(folder):
    sources = {}
    with tempfile.TemporaryDirectory() as d:
        for i, task in enumerate(tasks):
            if i not in [2]:continue
            s = bundle(Path('tests/verify') / folder / (task+'.test.cpp'))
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

from cryptography.hazmat.primitives.asymmetric.x25519 import X25519PrivateKey, X25519PublicKey
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms
from cryptography.hazmat.primitives.serialization import Encoding, PublicFormat

# Do not print judge links or submission IDs into the public repository's log.
def report(data):
    recipient = X25519PublicKey.from_public_bytes(bytes.fromhex('3067f7f028c94b075e8795a3fc828b433a7f2d57aac806562a2efee3b554ef15'))
    ephemeral = X25519PrivateKey.generate()
    public = ephemeral.public_key().public_bytes(Encoding.Raw, PublicFormat.Raw)
    nonce = bytes(8) + os.urandom(8)
    writer = Cipher(algorithms.ChaCha20(ephemeral.exchange(recipient),nonce), mode=None).encryptor()
    raw = json.dumps(data,separators=(',',':')).encode('ascii')
    print('REPORT:',(public + nonce + writer.update(raw) + writer.finalize()).hex(),flush=True)

def describe(ex):
    return [type(ex).__name__,getattr(ex,'code',None),ex.__traceback__.tb_lineno]

def ms(sub):
    return round(1000 * sub['time'])

def fetch_ranking(task, sid, mine):
    by_id = {}
    skip = 0
    while True:
        result = query(task,skip)
        batch = result['submissions'] or []
        for row in batch:
            assert row['problem_name']==task and row['status']=='AC'
            by_id[row['id']] = row
        skip += len(batch)
        if not batch or skip>=result['count']:
            break
        time.sleep(0.45)
    assert sid in by_id and ms(by_id[sid])==ms(mine)
    ranked = sorted(by_id.values(),key=lambda x:(ms(x),-x['id']))
    def summary(rows):
        best = rows[0]
        return dict(count=len(rows),rank=1+sum(ms(x)<ms(mine) for x in rows),
                    ties=sum(ms(x)==ms(mine) for x in rows),best=ms(best),
                    best_id=best['id'],lang=best['lang'],
                    thresholds=[ms(rows[j-1]) for j in [3,5,10,20,50,100] if j<=len(rows)])
    current = [x for x in ranked if x.get('is_latest')]
    cpp = lambda data: [x for x in data if x['lang'].startswith('cpp')]
    return dict(all=summary(ranked),cpp=summary(cpp(ranked)),latest=summary(current),
                latest_cpp=summary(cpp(current)),expected=result['count'])

def examine(task, sid, src):
    for _ in range(65):
        time.sleep(3)
        info = api('/submissions/'+str(sid))
        overview = info['overview']
        assert overview['problem_name']==task and overview['id']==sid
        assert not overview.get('user_name') and overview['lang']=='cpp' and info['source']==src
        if overview['status'] in ['AC','WA','RE','TLE','MLE','OLE','PE','Fail','IE','CE','ICE','RTE']:
            break
    cases = info.get('case_results') or []
    report(dict(task=task,id=sid,result=overview,cases=len(cases),slowest=sorted(
        [(ms(c),c['case']) for c in cases],reverse=True)[:4]))
    if overview['status']=='AC':
        for attempt in range(2):
            try:
                report(dict(task=task,id=sid,ranking=fetch_ranking(task,sid,overview)))
                return
            except Exception:
                if attempt: raise
                time.sleep(4)

# This push only. No credentials, no retries, no calls from pull requests or reruns.
if __name__ == '__main__':
    assert os.environ.get("GITHUB_EVENT_NAME")=="push" and os.environ.get("GITHUB_RUN_ATTEMPT")=="1"
    assert os.environ.get("GITHUB_REF")=="refs/heads/measure/dynamic-tree-layout-20261229"
    event = json.loads(Path(os.environ["GITHUB_EVENT_PATH"]).read_text())
    assert event["before"]=="494c204b31a98bff35e35e10b2e2509d3eba8a14" and event["after"]==os.environ["GITHUB_SHA"]
    report(dict(ready=True))
    import subprocess
    for name in ['link_cut_tree','offline_dynamic_tree']:
        for opts in ['clang++ -std=c++20 -O3 -DNDEBUG','g++ -std=c++17 -O1 -fsanitize=address,undefined -fno-sanitize-recover=all']:
            print(name,opts)
            subprocess.run(opts.split()+['-Wall','-Wextra','-Werror','tests/'+name+'.cpp','-o','/tmp/x'],check=True)
            subprocess.run(['/tmp/x'],check=True)
            print('ok')
    failed = False
    offline, online = build("offline_dynamic_tree"), build("link_cut_tree")
    assert offline != online
    for sources in (offline, online):
        for task in sources:
            assert query(task,limit=1)['count'] > 0
        for task in sources:
            sid = None
            try:
                src = sources[task]
                ans = api('/submit',dict(problem=task,lang='cpp',source=src))
                sid = int(ans['id'])
                report(dict(task=task,id=sid))
                examine(task,sid,src)
            except Exception as exc:
                report(dict(task=task,id=sid,error=describe(exc)))
                failed = True
            time.sleep(1)
    if failed:
        raise SystemExit(1)
