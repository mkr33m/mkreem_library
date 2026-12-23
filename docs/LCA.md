---
title: LCA
documentation_of: //Graph/LCA.hpp
---

## 概要

前処理した根付き木で、最小共通祖先、二点間の距離、パス上の頂点を求めます。辺数なら `get_dist`、重みの和なら `get_weighted_dist`、パス上を $k$ 辺進むなら `jump` を使います。根をクエリごとに指定して、最小共通祖先や部分木の頂点数を求めることもできます。

## 使用例

```cpp
#include "Graph/LCA.hpp"

Tree<int> tree(4);  // 根は 0。
tree.add_edge(0, 1, 2);
tree.add_edge(1, 2, 3);
tree.add_edge(1, 3, 5);
tree.build();
LCA lca(tree);

int ancestor = lca.lca(2, 3);             // 1
int edges = lca.get_dist(2, 3);            // 2
int weight = lca.get_weighted_dist(2, 3); // 8
int next = lca.jump(2, 3, 1);             // 1。2 から 1 辺先。

int rerooted = lca.lca(2, 3, 2);          // 根を 2 とみなすと 2。
int middle = lca.median(0, 2, 3);         // 1
auto path = lca.get_path(2, 3);           // 2, 1, 3 の順。
auto common = lca.path_intersection(2, 3, 0, 3); // {1, 3}
int subtree = lca.get_subtree_size(1, 2);  // 頂点 0, 1, 3 の 3 個。

bool anc = lca.is_ancestor(1, 3);         // true
bool on = lca.is_on_path(2, 3, 1);        // true
bool off = lca.is_on_path(2, 3, 0);       // false
```

## 操作早見表

| 操作 | 戻り値 |
| --- | --- |
| `lca(u, v)` | `u`, `v` の最小共通祖先。 |
| `lca(u, v, r)` | `r` を根とみなしたときの `u`, `v` の最小共通祖先。 |
| `median(u, v, w)` | `u` と `v`、`v` と `w`、`w` と `u` を結ぶ 3 本のパスすべてに含まれる唯一の頂点。 |
| `get_dist(u, v)` | 単純パス上の辺数。 |
| `get_weighted_dist(u, v)` | 単純パス上の辺の重みの和。祖先から各頂点までの重みの差とその和が型 `T` に収まる必要があります。 |
| `is_on_path(u, v, p)` | `p` が両端を含む単純パス上にあるか。 |
| `kth_ancestor(v, k)` | `v` から上へ $k$ 辺進んだ頂点。$k$ が負、または `v` の深さを超える場合は $-1$。 |
| `is_ancestor(u, v)` | `u` が `v` 自身またはその祖先か。$O(1)$ 時間。 |
| `jump(u, v, k)` | `u` から `v` への単純パス上で `u` から $k$ 辺進んだ頂点。$k\ge0$ とし、経路長を超えたら $-1$。 |
| `get_path(u, v)` | 両端を含む単純パスの頂点列を `u` から `v` への順に返す。`u == v` なら 1 頂点。 |
| `path_intersection(u, v, x, y)` | `u`–`v` と `x`–`y` の単純パスの共通部分の両端を `u` から `v` への順に返す。共通部分が 1 頂点 `a` なら `{a, a}`、空なら `{-1, -1}`。 |
| `get_subtree_size(v, r)` | `r` を根とみなしたときの `v` の部分木の頂点数。`v` 自身を含み、`v == r` なら $N$。 |

## 仕様

```cpp
template <typename T>
struct LCA;
```

## コンストラクタ

```cpp
LCA(const Tree<T>& tree);
```

`tree` は `build()` または `read()` で構築済みの非空の根付き木で、全頂点が根から到達できるものとします。親・深さ・部分木の区間を利用するため構築後に木を変更せず、`LCA` の生存中は参照先の木を保持してください。頂点数を $N$、根から最も深い頂点までの辺数（木の高さ）を $H$ として、構築時間・空間は $O(N\log(H+1))$ です。ダブリング表の段数が高さで決まるため、パスに近い木では $O(N\log N)$、浅い木ではそれより小さくなります。

## 操作

```cpp
int lca(int u, int v);
int lca(int u, int v, int r);
int median(int u, int v, int w);
int get_dist(int u, int v);
T get_weighted_dist(int u, int v);
bool is_on_path(int u, int v, int p);
int kth_ancestor(int v, int k);
bool is_ancestor(int u, int v);
int jump(int u, int v, int k);
std::vector<int> get_path(int u, int v);
std::pair<int, int> path_intersection(int u, int v, int x, int y);
int get_subtree_size(int v, int r);
```

頂点番号は $[0,N)$ とします。`is_ancestor` は $O(1)$ 時間です。`get_path` は返す頂点数を $K$ として $O(\log(H+1)+K)$ 時間、出力を含めて $O(K)$ の追加空間を使います。他の操作は最悪 $O(\log(H+1))$ 時間、$O(1)$ の追加空間です。`is_on_path` は祖先判定だけで決まる場合は $O(1)$ で、そうでない場合に $O(\log(H+1))$ かかります。

`lca(u, v, r)` と `get_subtree_size(v, r)` の根 `r` はその呼び出しにだけ適用されます。`median`、`get_path`、`path_intersection` は根や辺の重みに依存しません。
