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



for t in tasks[:2]:
    try:
        url='https://raw.githubusercontent.com/yosupo06/library-checker-problems/3fa0e478c1440b8cf2c0c119a49c3bca70b1cfb8/tree/'+t+'/gen/issue_1216.cpp'
        print(urlopen(url).read().decode()[-1500:])
    except Exception as e:print(type(e))
for t in tasks:
    leaders=query(t,limit=3)['submissions']
    for lang in ['cpp','rust']:
        row=next((s for s in leaders if s['lang']==lang),None)
        if not row:continue
        d=api('/submissions/'+str(row['id']))
        src=d['source']
        print(t,lang,len(src),sorted([(c['time'],c['case']) for c in d['case_results']], reverse=True)[:3])
        print('Functions', [x for x in re.findall(r'(?:fn|struct|class|void|inline (?:int|void)|auto|int|bool)\s+(\w+)\s*(?:\(|\{|<)',src) if len(x)>1 and x!='main'][-65:])
        time.sleep(.4)
