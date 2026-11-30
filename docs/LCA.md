---
title: LCA
documentation_of: //Graph/LCA.hpp
---

## 概要

前処理した根付き木で、最小共通祖先、二点間の距離、パス上の頂点を求めます。辺数なら `get_dist`、重みの和なら `get_weighted_dist`、パス上を $k$ 辺進むなら `jump` を使います。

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
```

## 操作早見表

| 操作 | 戻り値 |
| --- | --- |
| `lca(u, v)` | `u`, `v` の最小共通祖先。 |
| `get_dist(u, v)` | 単純パス上の辺数。 |
| `get_weighted_dist(u, v)` | 単純パス上の辺の重みの和。祖先から各頂点までの重みの差とその和が型 `T` に収まる必要があります。 |
| `is_on_path(u, v, p)` | `p` が両端を含む単純パス上にあるか。 |
| `kth_ancestor(v, k)` | `v` から上へ $k$ 辺進んだ頂点。$k$ が負、または `v` の深さを超える場合は $-1$。 |
| `is_ancestor(u, v)` | `u` が `v` 自身またはその祖先か。 |
| `jump(u, v, k)` | `u` から `v` への単純パス上で `u` から $k$ 辺進んだ頂点。$k\ge0$ とし、経路長を超えたら $-1$。 |

## 仕様

```cpp
template <typename T>
struct LCA;
```

## コンストラクタ

```cpp
LCA(const Tree<T>& tree);
```

`tree` は `build()` または `read()` で構築済みの非空の根付き木とします。親と深さを利用するため構築後に木を変更せず、`LCA` の生存中は参照先の木を保持してください。頂点数 $N$ に対して構築時間・空間は $O(N\log(N+1))$ です。

## 操作

```cpp
int lca(int u, int v);
int get_dist(int u, int v);
T get_weighted_dist(int u, int v);
bool is_on_path(int u, int v, int p);
int kth_ancestor(int v, int k);
bool is_ancestor(int u, int v);
int jump(int u, int v, int k);
```

頂点番号は $[0,N)$ とし、各操作は $O(\log(N+1))$ 時間です。
