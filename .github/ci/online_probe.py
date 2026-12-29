import time,urllib.request,re,html
from urllib.error import HTTPError
site="https://mkr33m.github.io/mkreem_library/"
revision="b3890775b8883314c1c82cc71dcf02e0132ded0e"
def page(path):
    with urllib.request.urlopen(site+path+'?revision='+revision,timeout=20) as resp:
        return resp.read().decode()
for _ in range(44):
    try:
        if page('source-revision.txt').strip()==revision:break
    except (OSError,HTTPError): pass
    time.sleep(8)
else: raise ValueError("Published revision changed")
print('Verified source revision', revision)
doc='DataStructure/LinkCutTree.hpp.html'
s=page(doc)
v=html.unescape(re.sub('<[^>]+>','',s))
for phrase in ['cut_unchecked','未集計','long_dirty_chain','NDEBUG','部分木','998244353','edge_side_prod']:
    assert phrase in v,phrase
    print('Verified reference',phrase)
for task in ['vertex_add_path_sum','vertex_set_path_composite','vertex_add_subtree_sum']:
    link='tests/verify/link_cut_tree/dynamic_tree_'+task+'.test.cpp'
    assert link in s and '/blob/'+revision+'/DataStructure/LinkCutTree.hpp' in s
    assert 'judge.yosupo.jp/problem/dynamic_tree_'+task in page(link+'.html')
    print('Verified link',link)
print(site+doc)