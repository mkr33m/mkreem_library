---
title: Tree Doubling
documentation_of: //Graph/TreeDoubling.hpp
---

## 概要

構築済みの Tree の祖先方向にダブリングを行い、祖先やパス上の頂点を取得します。必要に応じて、木の頂点または方向ごとの辺のモノイド積を取得できます。移動と集計は同じ祖先テーブルを利用し、既存の LCA と同じ親・深さの定義に従います。

## 使用例

```cpp
#include "Graph/TreeDoubling.hpp"
#include <string>

Tree<int> tree(3);
tree.add_edge(0, 1, 4);
tree.add_edge(1, 2, 7);
tree.build();
TreeDoubling<> plain(tree);
int anc = plain.kth_ancestor(2, 2); // 0
int by_weight = plain.weighted_ancestor(2, 10); // 1

std::vector<std::string> val{"a", "b", "c"};
constexpr auto cat = [](std::string a, std::string b) { return a + b; };
constexpr auto empty = [] { return std::string(); };
TreeDoubling<std::string, cat, empty> agg(tree, val);
std::string path = agg.path_prod(2, 0); // "cba"
auto edges = TreeDoubling<std::string, cat, empty>::from_edges(tree, val);
std::string edge_path = edges.path_prod(0, 2); // "bc"
```

## 構築

`TreeDoubling<S=void,op=nullptr,e=nullptr,T=int>` の T は元の Tree の重み型です。`TreeDoubling<>(tree)` は移動のみ、`TreeDoubling<S,op,e,T>(tree, V)` は頂点値、`from_edges(tree, up, down)` は各頂点とその親を結ぶ辺の値で構築します。up[v] は v から親、down[v] は親から v の値で、根の値は使いません。`from_edges(tree,V)` は両方向が同じ値の場合です。Tree の `build()` を先に実行します。

## 操作

| 操作 | 意味 |
| --- | --- |
| `size()`, `depth(v)` | 頂点数、根からの深さ |
| `kth_ancestor(v,k)`, `to(v,k)` | k 個上の祖先（ない場合 -1） |
| `jump(v,k)` | kth_ancestor と同じ |
| `lca(u,v)` | 最小共通祖先 |
| `is_ancestor(u,v)` | u が v の祖先か |
| `dist(u,v)`, `weighted_dist(u,v)` | 辺数、重み付き距離 |
| `jump(u,v,k)` | u から v のパス上の k 個先（ない場合 -1） |
| `ancestor_prod(v,k)` | 祖先方向に k 個の値の積 |
| `ancestor_prod(v,l,r)` | 祖先方向の半開区間積 |
| `ancestor_jump(v,k)` | k 個の値の積と移動先の pair（移動先、積） |
| `path_prod(u,v)` | u から v 方向のパス全体の頂点・辺の積 |
| `max_right(v,pred)` | 単調述語を満たす最大の祖先移動回数 |
| `max_right_ancestor(v,pred)` | 上記の祖先 |
| `weighted_ancestor(v,budget)` | 重み付き距離 budget 以下の最遠祖先（非負重み） |

積系および述語探索にはモノイド版を使用してください。祖先方向の積は始点から順に、頂点版では最大で depth(v)+1 個（根も含む）、辺版では最大 depth(v) 個です。`path_prod` では頂点版は始点・終点を含み LCA を一度だけ、辺版はパスを構成する側の各辺を一度ずつ使います。非可換モノイドでも訪問方向を保持します。

述語は単位元で真、祖先方向の区間積が増えるにつれ真から偽に単調に変化する必要があります。探索は根を超えず、候補となる祖先自身の値は含めません。重み付き祖先探索は全辺の重みが非負の場合に利用できます。

## 計算量

構築時間と空間は $O(N(1+\log N))$、各クエリは $O(1+\log N)$、頂点数・深さの取得は $O(1)$ です。
