---
title: LCA
documentation_of: //Graph/LCA.hpp
---

## 概要

根付き木の親をダブリングして、最小共通祖先、距離、経路上の頂点を求めます。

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

| 操作 | 戻り値 |
| --- | --- |
| `lca(u, v)` | `u`, `v` の最小共通祖先。 |
| `get_dist(u, v)` | 単純パス上の辺数。 |
| `get_weighted_dist(u, v)` | 単純パス上の辺の重みの和。祖先から各頂点までの重みの差とその和が型 `T` に収まる必要があります。 |
| `is_on_path(u, v, p)` | `p` が両端を含む単純パス上にあるか。 |
| `kth_ancestor(v, k)` | `v` から上へ $k$ 辺進んだ頂点。$k$ が負、または `v` の深さを超える場合は $-1$。 |
| `is_ancestor(u, v)` | `u` が `v` 自身またはその祖先か。 |
| `jump(u, v, k)` | `u` から `v` への単純パス上で `u` から $k$ 辺進んだ頂点。$k\ge0$ とし、経路長を超えたら $-1$。 |
